#pragma once

#include <cstddef>
#include <vector>

namespace kook::dsp {

// Computes a Hann-windowed magnitude spectrum (in dBFS) and harmonic energy check.
class SpectrumAnalyzer {
public:
    explicit SpectrumAnalyzer(size_t fftSize = 4096, double sampleRate = 48000.0);

    void setSampleRate(double sr) { sampleRate_ = sr; }
    size_t fftSize() const { return fftSize_; }
    double sampleRate() const { return sampleRate_; }

    // Computes magnitude in dBFS (size = fftSize/2 + 1).
    std::vector<float> computeMagnitudeDb(const float* samples, size_t n) const;

    // Evaluates linear magnitude spectrum (size = fftSize/2 + 1) and returns a weighted
    // harmonic-comb score for candidate fundamental freq f0. Used to disambiguate octave errors.
    static double harmonicScore(const std::vector<double>& mag,
                                double sampleRate,
                                size_t fftSize,
                                double f0,
                                int numHarmonics = 6);

    static std::vector<double> computeMagnitudeLinear(const float* samples,
                                                      size_t n,
                                                      size_t fftSize);

    // Peak linear magnitude around `freq` within ±radiusBins.
    static double peakAround(const std::vector<double>& mag,
                             double sampleRate,
                             size_t fftSize,
                             double freq,
                             int radiusBins = 2);

    // Median local noise floor around `freq` (bins [center-12..center-4] U [center+4..center+12]).
    static double localNoiseFloor(const std::vector<double>& mag,
                                  double sampleRate,
                                  size_t fftSize,
                                  double freq);

    // Zero-phase forward-backward 2nd-order Butterworth low-pass filter (4th-order roll-off).
    static void lowPassZeroPhase(std::vector<float>& samples,
                                 double sampleRate,
                                 double cutoffHz);

private:
    size_t fftSize_ = 4096;
    double sampleRate_ = 48000.0;
};

} // namespace kook::dsp
