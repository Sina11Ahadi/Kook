#pragma once

#include "kook/dsp/mpm.hpp"

namespace kook::dsp {

// YIN pitch detector (FFT-accelerated difference function).
class YinDetector {
public:
    explicit YinDetector(double sampleRate = 48000.0,
                         double minFreq = 60.0,
                         double maxFreq = 2000.0,
                         double threshold = 0.15);

    void setSampleRate(double sr);
    PitchEstimate detect(const float* samples, size_t n);

private:
    double sampleRate_ = 48000.0;
    double minFreq_ = 60.0;
    double maxFreq_ = 2000.0;
    double threshold_ = 0.15;
};

} // namespace kook::dsp
