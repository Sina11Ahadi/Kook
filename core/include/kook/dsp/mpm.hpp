#pragma once

#include <vector>

namespace kook::dsp {

struct PitchEstimate {
    double freq = 0.0;
    double clarity = 0.0; // [0..1]
};

// Refines a pitch estimate onto the true fundamental partial using a narrow Hann-windowed
// DTFT golden-section search. Guards against stiff-string inharmonicity and works even
// when the 2nd harmonic exceeds the fundamental.
double refineFundamentalDtft(const float* samples,
                             size_t n,
                             double sampleRate,
                             double fEst,
                             double searchCents = 10.0,
                             double minFundToSecondRatio = 0.08);

// McLeod Pitch Method (NSDF computed via zero-padded FFT autocorrelation).
class MpmDetector {
public:
    explicit MpmDetector(double sampleRate = 48000.0,
                         double minFreq = 60.0,
                         double maxFreq = 2000.0,
                         double cutoff = 0.9);

    void setSampleRate(double sr);
    PitchEstimate detect(const float* samples, size_t n);

private:
    double sampleRate_ = 48000.0;
    double minFreq_ = 60.0;
    double maxFreq_ = 2000.0;
    double cutoff_ = 0.9;
};

} // namespace kook::dsp
