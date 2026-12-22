#pragma once

#include <vector>

namespace kook::dsp {

struct BeatResult {
    bool valid = false;
    double beatHz = 0.0;      // Detected amplitude-modulation frequency (0.3..15 Hz)
    double depth = 0.0;       // Normalized modulation depth [0..1]
    double spreadCents = 0.0; // Approx detuning spread corresponding to beatHz at carrier freq
};

// Measures unison beating on a 4-string santur course from the post-onset amplitude envelope.
class BeatAnalyzer {
public:
    explicit BeatAnalyzer(double sampleRate = 48000.0,
                          double envRateHz = 200.0,
                          double maxSeconds = 2.0);

    void setSampleRate(double sr);
    void reset();
    void push(const float* samples, size_t n);

    // carrierFreq is used to convert beatHz -> approximate spread in cents.
    BeatResult analyze(double carrierFreq) const;

    size_t envelopeSize() const { return envelope_.size(); }

private:
    double sampleRate_ = 48000.0;
    double envRateHz_ = 200.0;
    double maxSeconds_ = 2.0;

    size_t blockSamples_ = 240;
    double sumSq_ = 0.0;
    size_t count_ = 0;
    std::vector<double> envelope_;
};

} // namespace kook::dsp
