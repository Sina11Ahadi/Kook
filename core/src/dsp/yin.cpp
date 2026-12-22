#include "kook/dsp/yin.hpp"
#include "kook/dsp/fft.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kook::dsp {

namespace {
double parabolicInterpolationMin(const std::vector<double>& y, size_t idx) {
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
} // namespace

YinDetector::YinDetector(double sampleRate, double minFreq, double maxFreq, double threshold)
    : sampleRate_(sampleRate), minFreq_(minFreq), maxFreq_(maxFreq), threshold_(threshold) {}

void YinDetector::setSampleRate(double sr) {
    sampleRate_ = sr;
}

PitchEstimate YinDetector::detect(const float* samples, size_t n) {
    PitchEstimate out;
    if (!samples || n < 64) return out;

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

    const size_t maxTau = std::min(n / 2, static_cast<size_t>(std::ceil(sampleRate_ / minFreq_)));
    const size_t minTau = std::max<size_t>(2, static_cast<size_t>(std::floor(sampleRate_ / maxFreq_)));
    if (minTau >= maxTau) return out;

    // Difference function d(tau) = m(tau) - 2*acf(tau)
    // and cumulative mean normalized difference d'(tau)
    std::vector<double> cmnd(maxTau + 1, 1.0);
    double runningSum = 0.0;
    for (size_t tau = 1; tau <= maxTau; ++tau) {
        const double acf = buf[tau].real();
        const double m = prefixSq[n - tau] + (totalSq - prefixSq[tau]);
        const double d = std::max(0.0, m - 2.0 * acf);
        runningSum += d;
        if (runningSum > 1e-12) {
            cmnd[tau] = d * static_cast<double>(tau) / runningSum;
        } else {
            cmnd[tau] = 1.0;
        }
    }

    size_t bestTau = 0;
    for (size_t tau = minTau; tau <= maxTau; ++tau) {
        if (cmnd[tau] < threshold_) {
            while (tau + 1 <= maxTau && cmnd[tau + 1] < cmnd[tau]) {
                ++tau;
            }
            bestTau = tau;
            break;
        }
    }

    if (bestTau == 0) {
        double minVal = cmnd[minTau];
        bestTau = minTau;
        for (size_t tau = minTau + 1; tau <= maxTau; ++tau) {
            if (cmnd[tau] < minVal) {
                minVal = cmnd[tau];
                bestTau = tau;
            }
        }
    }

    const double refinedTau = parabolicInterpolationMin(cmnd, bestTau);
    if (refinedTau <= 0.0) return out;

    const double freq = sampleRate_ / refinedTau;
    if (freq < minFreq_ || freq > maxFreq_) return out;

    out.freq = freq;
    out.clarity = std::clamp(1.0 - cmnd[bestTau], 0.0, 1.0);
    return out;
}

} // namespace kook::dsp
