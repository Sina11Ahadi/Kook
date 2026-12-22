#include "kook/dsp/beat_analyzer.hpp"
#include "kook/dsp/fft.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kook::dsp {

BeatAnalyzer::BeatAnalyzer(double sampleRate, double envRateHz, double maxSeconds)
    : sampleRate_(sampleRate), envRateHz_(envRateHz), maxSeconds_(maxSeconds) {
    blockSamples_ = std::max<size_t>(1, static_cast<size_t>(std::llround(sampleRate_ / envRateHz_)));
    envelope_.reserve(static_cast<size_t>(envRateHz_ * maxSeconds_) + 16);
}

void BeatAnalyzer::setSampleRate(double sr) {
    sampleRate_ = sr;
    blockSamples_ = std::max<size_t>(1, static_cast<size_t>(std::llround(sampleRate_ / envRateHz_)));
    reset();
}

void BeatAnalyzer::reset() {
    sumSq_ = 0.0;
    count_ = 0;
    envelope_.clear();
}

void BeatAnalyzer::push(const float* samples, size_t n) {
    if (!samples || n == 0) return;
    const size_t maxEnv = static_cast<size_t>(envRateHz_ * maxSeconds_);

    for (size_t i = 0; i < n; ++i) {
        if (envelope_.size() >= maxEnv) break;
        const double v = static_cast<double>(samples[i]);
        sumSq_ += v * v;
        ++count_;
        if (count_ >= blockSamples_) {
            const double rms = std::sqrt(sumSq_ / static_cast<double>(count_));
            envelope_.push_back(rms);
            sumSq_ = 0.0;
            count_ = 0;
        }
    }
}

BeatResult BeatAnalyzer::analyze(double carrierFreq) const {
    BeatResult res;
    // Skip first ~8 frames (~40 ms) to avoid hammer attack transient
    const size_t skip = std::min<size_t>(8, envelope_.size());
    const size_t avail = envelope_.size() - skip;
    // Require at least ~0.5 s of sustain envelope for meaningful beat rate detection
    const size_t minFrames = static_cast<size_t>(envRateHz_ * 0.5);
    if (avail < minFrames) return res;

    // Collect log-envelope values where amplitude is still meaningful
    double maxEnv = 0.0;
    for (size_t i = skip; i < envelope_.size(); ++i) {
        if (envelope_[i] > maxEnv) maxEnv = envelope_[i];
    }
    if (maxEnv < 1e-4) return res;

    std::vector<double> logEnv;
    logEnv.reserve(avail);
    const double floorVal = maxEnv * 0.03;
    for (size_t i = skip; i < envelope_.size(); ++i) {
        if (envelope_[i] < floorVal) break;
        logEnv.push_back(std::log(envelope_[i] + 1e-9));
    }
    if (logEnv.size() < minFrames) return res;

    // Linear fit (least-squares) on logEnv to remove exponential decay
    const double N = static_cast<double>(logEnv.size());
    double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
    for (size_t i = 0; i < logEnv.size(); ++i) {
        const double x = static_cast<double>(i);
        const double y = logEnv[i];
        sx += x;
        sy += y;
        sxx += x * x;
        sxy += x * y;
    }
    const double denom = N * sxx - sx * sx;
    double slope = 0.0;
    double intercept = sy / N;
    if (std::fabs(denom) > 1e-12) {
        slope = (N * sxy - sx * sy) / denom;
        intercept = (sy - slope * sx) / N;
    }

    // Residual in normalized linear modulation space: exp(residual) - 1
    std::vector<double> resid(logEnv.size(), 0.0);
    double residSq = 0.0;
    for (size_t i = 0; i < logEnv.size(); ++i) {
        const double trend = intercept + slope * static_cast<double>(i);
        const double r = std::exp(std::clamp(logEnv[i] - trend, -3.0, 3.0)) - 1.0;
        resid[i] = r;
        residSq += r * r;
    }
    const double residRms = std::sqrt(residSq / N);
    res.depth = std::clamp(residRms * std::sqrt(2.0), 0.0, 1.0);

    // Require discernible amplitude modulation
    if (res.depth < 0.08) return res;

    // Zero-padded FFT of Hann-windowed residual
    const size_t fftSize = std::max<size_t>(1024, nextPowerOfTwo(resid.size() * 4));
    std::vector<double> win = hannWindow(resid.size());
    std::vector<Complex> buf(fftSize, Complex(0.0, 0.0));
    double winSum = 0.0;
    for (size_t i = 0; i < resid.size(); ++i) {
        buf[i] = Complex(resid[i] * win[i], 0.0);
        winSum += win[i];
    }
    if (winSum <= 1e-9) return res;

    fft(buf, false);

    const double binHz = envRateHz_ / static_cast<double>(fftSize);
    const size_t minBin = std::max<size_t>(1, static_cast<size_t>(std::ceil(0.3 / binHz)));
    const size_t maxBin = std::min(fftSize / 2 - 1, static_cast<size_t>(std::floor(15.0 / binHz)));
    if (minBin >= maxBin) return res;

    size_t bestBin = minBin;
    double bestMag = 0.0;
    double sumMag = 0.0;
    for (size_t k = minBin; k <= maxBin; ++k) {
        double m = std::abs(buf[k]);
        sumMag += m;
        if (m > bestMag) {
            bestMag = m;
            bestBin = k;
        }
    }

    const double avgMag = sumMag / static_cast<double>(maxBin - minBin + 1);
    if (bestMag < avgMag * 2.5) {
        return res;
    }

    // Parabolic interpolation around bestBin
    double refinedBin = static_cast<double>(bestBin);
    if (bestBin > minBin && bestBin < maxBin) {
        const double a = std::abs(buf[bestBin - 1]);
        const double b = std::abs(buf[bestBin]);
        const double c = std::abs(buf[bestBin + 1]);
        const double d = a - 2.0 * b + c;
        if (std::fabs(d) > 1e-12) {
            refinedBin += std::clamp(0.5 * (a - c) / d, -0.5, 0.5);
        }
    }

    res.valid = true;
    res.beatHz = refinedBin * binHz;
    if (carrierFreq > 1.0) {
        res.spreadCents = 1200.0 * std::log2((carrierFreq + res.beatHz) / carrierFreq);
    }
    return res;
}

} // namespace kook::dsp
