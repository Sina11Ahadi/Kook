#include "kook/dsp/spectrum.hpp"
#include "kook/dsp/fft.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kook::dsp {

SpectrumAnalyzer::SpectrumAnalyzer(size_t fftSize, double sampleRate)
    : fftSize_(nextPowerOfTwo(fftSize)), sampleRate_(sampleRate) {}

std::vector<double> SpectrumAnalyzer::computeMagnitudeLinear(const float* samples,
                                                             size_t n,
                                                             size_t fftSize) {
    fftSize = nextPowerOfTwo(fftSize);
    const size_t useN = std::min(n, fftSize);
    std::vector<double> win = hannWindow(useN);
    double winSum = 0.0;
    for (double w : win) winSum += w;
    if (winSum < 1e-9) winSum = 1.0;

    std::vector<Complex> buf(fftSize, Complex(0.0, 0.0));
    for (size_t i = 0; i < useN; ++i) {
        buf[i] = Complex(static_cast<double>(samples[i]) * win[i], 0.0);
    }
    fft(buf, false);

    const size_t bins = fftSize / 2 + 1;
    std::vector<double> mag(bins, 0.0);
    for (size_t k = 0; k < bins; ++k) {
        double scale = (k == 0 || k == bins - 1) ? 1.0 : 2.0;
        mag[k] = scale * std::abs(buf[k]) / winSum;
    }
    return mag;
}

std::vector<float> SpectrumAnalyzer::computeMagnitudeDb(const float* samples, size_t n) const {
    auto lin = computeMagnitudeLinear(samples, n, fftSize_);
    std::vector<float> db(lin.size(), -120.0f);
    for (size_t i = 0; i < lin.size(); ++i) {
        db[i] = (lin[i] > 1e-6) ? static_cast<float>(20.0 * std::log10(lin[i])) : -120.0f;
    }
    return db;
}

double SpectrumAnalyzer::harmonicScore(const std::vector<double>& mag,
                                       double sampleRate,
                                       size_t fftSize,
                                       double f0,
                                       int numHarmonics) {
    if (f0 <= 10.0 || mag.empty() || fftSize == 0) return 0.0;
    const double binHz = sampleRate / static_cast<double>(fftSize);
    const double nyquist = sampleRate * 0.5;
    double score = 0.0;

    // Emphasize fundamental presence strongly so an octave-low candidate doesn't win
    // purely by picking up even harmonics.
    for (int h = 1; h <= numHarmonics; ++h) {
        const double fh = f0 * static_cast<double>(h);
        if (fh >= nyquist * 0.95) break;
        const size_t center = static_cast<size_t>(std::llround(fh / binHz));
        if (center >= mag.size()) break;
        const size_t lo = (center > 2) ? center - 2 : 0;
        const size_t hi = std::min(mag.size() - 1, center + 2);
        double peak = 0.0;
        for (size_t k = lo; k <= hi; ++k) {
            if (mag[k] > peak) peak = mag[k];
        }
        const double weight = (h == 1) ? 1.5 : (1.0 / std::sqrt(static_cast<double>(h)));
        score += weight * peak;
    }
    return score;
}

double SpectrumAnalyzer::peakAround(const std::vector<double>& mag,
                                    double sampleRate,
                                    size_t fftSize,
                                    double freq,
                                    int radiusBins) {
    if (mag.empty() || fftSize == 0 || sampleRate <= 0.0 || freq <= 0.0) return 0.0;
    const double binHz = sampleRate / static_cast<double>(fftSize);
    const int center = static_cast<int>(std::llround(freq / binHz));
    const int maxIdx = static_cast<int>(mag.size()) - 1;
    if (center < 0 || center > maxIdx) return 0.0;
    const int lo = std::max(1, center - radiusBins);
    const int hi = std::min(maxIdx, center + radiusBins);
    double peak = 0.0;
    for (int k = lo; k <= hi; ++k) {
        if (mag[static_cast<size_t>(k)] > peak) {
            peak = mag[static_cast<size_t>(k)];
        }
    }
    return peak;
}

double SpectrumAnalyzer::localNoiseFloor(const std::vector<double>& mag,
                                         double sampleRate,
                                         size_t fftSize,
                                         double freq) {
    if (mag.empty() || fftSize == 0 || sampleRate <= 0.0 || freq <= 0.0) return 1e-9;
    const double binHz = sampleRate / static_cast<double>(fftSize);
    const int center = static_cast<int>(std::llround(freq / binHz));
    const int maxIdx = static_cast<int>(mag.size()) - 1;

    std::vector<double> vals;
    vals.reserve(18);
    for (int d = 4; d <= 12; ++d) {
        if (center - d >= 1 && center - d <= maxIdx) {
            vals.push_back(mag[static_cast<size_t>(center - d)]);
        }
        if (center + d >= 1 && center + d <= maxIdx) {
            vals.push_back(mag[static_cast<size_t>(center + d)]);
        }
    }
    if (vals.empty()) return 1e-9;
    std::sort(vals.begin(), vals.end());
    const size_t mid = vals.size() / 2;
    const double med = (vals.size() % 2 == 1) ? vals[mid] : 0.5 * (vals[mid - 1] + vals[mid]);
    return std::max(med, 1e-7);
}

void SpectrumAnalyzer::lowPassZeroPhase(std::vector<float>& samples,
                                        double sampleRate,
                                        double cutoffHz) {
    if (samples.size() < 4 || sampleRate <= 0.0) return;
    const double fc = std::clamp(cutoffHz, 80.0, 0.42 * sampleRate);
    constexpr double kPi = 3.14159265358979323846;
    const double w0 = 2.0 * kPi * fc / sampleRate;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / std::sqrt(2.0); // Q = 1/sqrt(2) Butterworth

    const double a0 = 1.0 + alpha;
    const double b0 = ((1.0 - cosW0) * 0.5) / a0;
    const double b1 = (1.0 - cosW0) / a0;
    const double b2 = b0;
    const double a1 = (-2.0 * cosW0) / a0;
    const double a2 = (1.0 - alpha) / a0;

    std::vector<double> tmp(samples.size(), 0.0);
    double x1 = 0.0, x2 = 0.0, y1 = 0.0, y2 = 0.0;
    for (size_t i = 0; i < samples.size(); ++i) {
        const double x0 = static_cast<double>(samples[i]);
        const double y0 = b0 * x0 + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        tmp[i] = y0;
        x2 = x1; x1 = x0;
        y2 = y1; y1 = y0;
    }

    // Reverse pass for zero phase shift
    x1 = x2 = y1 = y2 = 0.0;
    for (size_t i = samples.size(); i-- > 0;) {
        const double x0 = tmp[i];
        const double y0 = b0 * x0 + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        samples[i] = static_cast<float>(y0);
        x2 = x1; x1 = x0;
        y2 = y1; y1 = y0;
    }
}

} // namespace kook::dsp
