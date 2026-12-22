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

} // namespace kook::dsp
