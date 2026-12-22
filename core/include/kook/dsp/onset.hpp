#pragma once

#include <cstddef>

namespace kook::dsp {

// Tracks RMS level, noise gate, onset detection, and post-onset transient blanking.
class OnsetDetector {
public:
    explicit OnsetDetector(double sampleRate = 48000.0,
                           double gateDb = -50.0,
                           double onsetRiseDb = 6.0,
                           double blankMs = 40.0);

    void setSampleRate(double sr);
    void setGateDb(double db) { gateDb_ = db; }
    double gateDb() const { return gateDb_; }
    void reset();

    struct Result {
        double rmsDb = -120.0;
        bool aboveGate = false;
        bool onset = false;
        bool inBlank = false;
    };

    Result processHop(const float* samples, size_t n);

private:
    double sampleRate_ = 48000.0;
    double gateDb_ = -50.0;
    double onsetRiseDb_ = 6.0;
    double blankMs_ = 40.0;

    double prevRmsDb_ = -120.0;
    double samplesUntilActive_ = 0.0;
    double samplesSinceOnset_ = 1e9;
    bool initialized_ = false;
};

} // namespace kook::dsp
