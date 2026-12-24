#include "kook/dsp/mpm.hpp"
#include "kook/dsp/fft.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kook::dsp {

namespace {
constexpr double kPi = 3.14159265358979323846;

double parabolicInterpolation(const std::vector<double>& y, size_t idx) {
    if (idx == 0 || idx + 1 >= y.size()) return static_cast<double>(idx);
    const double a = y[idx - 1];
    const double b = y[idx];
    const double c = y[idx + 1];
    const double denom = (a - 2.0 * b + c);
    if (std::fabs(denom) < 1e-12) return static_cast<double>(idx);
    double delta = 0.5 * (a - c) / denom;
    delta = std::clamp(delta, -1.0, 1.0);
    return static_cast<double>(idx) + delta;
}

double dtftMag(const std::vector<double>& windowed, double sampleRate, double freq) {
    const double omega = 2.0 * kPi * freq / sampleRate;
    const double cosW = std::cos(omega);
    const double sinW = std::sin(omega);
    double c = 1.0;
    double s = 0.0;
    double re = 0.0;
    double im = 0.0;
    for (size_t i = 0; i < windowed.size(); ++i) {
        const double x = windowed[i];
        re += x * c;
        im -= x * s;
        const double nc = c * cosW - s * sinW;
        const double ns = s * cosW + c * sinW;
        c = nc;
        s = ns;
    }
    return std::hypot(re, im);
}

} // namespace

// Refines a pitch estimate onto the true fundamental partial using a narrow Hann-windowed
// DTFT golden-section search. Guards against stiff-string inharmonicity (e.g. santur/piano
// steel strings where upper harmonics pull autocorrelation slightly sharp) and stays locked
// on f0 even when the 2nd harmonic exceeds the fundamental.
double refineFundamentalDtft(const float* samples,
                             size_t n,
                             double sampleRate,
                             double fEst,
                             double searchCents,
                             double minFundToSecondRatio) {
    if (!samples || n < 64 || sampleRate <= 0.0 || fEst <= 10.0) return fEst;

    double mean = 0.0;
    for (size_t i = 0; i < n; ++i) mean += samples[i];
    mean /= static_cast<double>(n);

    const double invDenom = 1.0 / static_cast<double>(n - 1);
    std::vector<double> windowed(n);
    for (size_t i = 0; i < n; ++i) {
        const double w = 0.5 * (1.0 - std::cos(2.0 * kPi * static_cast<double>(i) * invDenom));
        windowed[i] = (static_cast<double>(samples[i]) - mean) * w;
    }

    const double mag1 = dtftMag(windowed, sampleRate, fEst);
    const double mag2 = (2.0 * fEst < sampleRate * 0.48)
                            ? dtftMag(windowed, sampleRate, 2.0 * fEst)
                            : 0.0;
    // Only refine if the fundamental itself is clearly present (not a missing-fundamental case)
    if (mag1 < 1e-6 || (mag2 > 0.0 && mag1 < minFundToSecondRatio * mag2)) {
        return fEst;
    }

    const double sc = std::max(2.0, std::min(40.0, searchCents));
    double a = fEst * std::pow(2.0, -sc / 1200.0);
    double b = fEst * std::pow(2.0,  sc / 1200.0);
    constexpr double kPhi = 0.6180339887498949;
    double c = b - kPhi * (b - a);
    double d = a + kPhi * (b - a);
    double fc = dtftMag(windowed, sampleRate, c);
    double fd = dtftMag(windowed, sampleRate, d);

    for (int iter = 0; iter < 18; ++iter) {
        if (fc < fd) {
            a = c;
            c = d;
            fc = fd;
            d = a + kPhi * (b - a);
            fd = dtftMag(windowed, sampleRate, d);
        } else {
            b = d;
            d = c;
            fd = fc;
            c = b - kPhi * (b - a);
            fc = dtftMag(windowed, sampleRate, c);
        }
    }
    return 0.5 * (a + b);
}

MpmDetector::MpmDetector(double sampleRate, double minFreq, double maxFreq, double cutoff)
    : sampleRate_(sampleRate), minFreq_(minFreq), maxFreq_(maxFreq), cutoff_(cutoff) {}

void MpmDetector::setSampleRate(double sr) {
    sampleRate_ = sr;
}

PitchEstimate MpmDetector::detect(const float* samples, size_t n) {
    PitchEstimate out;
    if (!samples || n < 64) return out;

    // Remove DC offset for cleaner NSDF
    double mean = 0.0;
    for (size_t i = 0; i < n; ++i) mean += samples[i];
    mean /= static_cast<double>(n);

    const size_t fftSize = nextPowerOfTwo(2 * n);
    std::vector<Complex> buf(fftSize, Complex(0.0, 0.0));
    std::vector<double> prefixSq(n + 1, 0.0);

    for (size_t i = 0; i < n; ++i) {
        double v = static_cast<double>(samples[i]) - mean;
        buf[i] = Complex(v, 0.0);
        prefixSq[i + 1] = prefixSq[i] + v * v;
    }

    const double totalSq = prefixSq[n];
    if (totalSq < 1e-10) return out;

    fft(buf, false);
    for (auto& c : buf) {
        c = c * std::conj(c);
    }
    fft(buf, true);

    const size_t maxTau = std::min(n - 2, static_cast<size_t>(std::ceil(sampleRate_ / minFreq_)));
    const size_t minTau = std::max<size_t>(2, static_cast<size_t>(std::floor(sampleRate_ / maxFreq_)));
    if (minTau >= maxTau) return out;

    std::vector<double> nsdf(maxTau + 1, 0.0);
    for (size_t tau = 0; tau <= maxTau; ++tau) {
        const double acf = buf[tau].real();
        const double m = prefixSq[n - tau] + (totalSq - prefixSq[tau]);
        if (m > 1e-12) {
            nsdf[tau] = (2.0 * acf) / m;
        }
    }

    // Collect key maxima (one peak per positive lobe after the first negative zero-crossing)
    struct Peak {
        size_t tau = 0;
        double val = 0.0;
    };
    std::vector<Peak> peaks;

    size_t i = 1;
    // Skip initial positive lobe around tau = 0
    while (i <= maxTau && nsdf[i] > 0.0) ++i;
    while (i <= maxTau && nsdf[i] <= 0.0) ++i;

    double maxVal = 0.0;
    while (i <= maxTau) {
        size_t bestIdx = i;
        double bestVal = nsdf[i];
        while (i <= maxTau && nsdf[i] > 0.0) {
            if (nsdf[i] > bestVal) {
                bestVal = nsdf[i];
                bestIdx = i;
            }
            ++i;
        }
        if (bestIdx >= minTau && bestIdx <= maxTau && bestVal > 0.0) {
            peaks.push_back({bestIdx, bestVal});
            if (bestVal > maxVal) maxVal = bestVal;
        }
        while (i <= maxTau && nsdf[i] <= 0.0) ++i;
    }

    if (peaks.empty() || maxVal <= 0.0) return out;

    const double threshold = cutoff_ * maxVal;
    Peak chosen = peaks.front();
    for (const auto& p : peaks) {
        if (p.val >= threshold) {
            chosen = p;
            break;
        }
    }

    const double refinedTau = parabolicInterpolation(nsdf, chosen.tau);
    if (refinedTau <= 0.0) return out;

    const double rawFreq = sampleRate_ / refinedTau;
    if (rawFreq < minFreq_ || rawFreq > maxFreq_) return out;

    const double freq = refineFundamentalDtft(samples, n, sampleRate_, rawFreq, 10.0, 0.08);
    out.freq = (freq >= minFreq_ && freq <= maxFreq_) ? freq : rawFreq;
    out.clarity = std::clamp(chosen.val, 0.0, 1.0);
    return out;
}

} // namespace kook::dsp
