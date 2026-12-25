#pragma once

#include "kook/dsp/beat_analyzer.hpp"
#include "kook/dsp/mpm.hpp"
#include "kook/dsp/onset.hpp"
#include "kook/dsp/spectrum.hpp"
#include "kook/dsp/yin.hpp"
#include "kook/theory/tuning.hpp"

#include <deque>
#include <string>
#include <vector>

namespace kook {

enum class BridgeAdvice : int {
    None      = 0,
    InPlace   = 1,
    MoveRight = 2, // High is sharp -> left segment too short -> move bridge right (toward center)
    MoveLeft  = 3  // High is flat  -> left segment too long  -> move bridge left (toward edge)
};

struct BridgeCheckResult {
    BridgeAdvice advice = BridgeAdvice::None;
    double octaveErrorCents = 0.0; // H - 2*M in cents
    std::string messageEn;
    std::string messageFa;
};

struct Reading {
    bool valid = false;
    bool holding = false;       // true if holding last stable pitch while fading
    bool onset = false;
    double rmsDb = -120.0;
    double freq = 0.0;
    double clarity = 0.0;
    std::vector<std::string> candidateIds; // 1 id, or 2 when ambiguous (L8/M1 or L9/M2)
    std::string matchedId;                 // primary id (or locked target id)
    double targetFreq = 0.0;
    double cents = 0.0;                    // smoothed cents relative to targetFreq
    double beatHz = 0.0;
    double beatDepth = 0.0;
    double beatSpreadCents = 0.0;
    std::vector<float> spectrumDb;         // magnitude dBFS (optional, length fftSize/2 + 1)
};

class TunerEngine {
public:
    explicit TunerEngine(double sampleRate = 48000.0,
                         size_t windowSize = 4096,
                         size_t hopSize = 1024);

    void setSampleRate(double sr);
    double sampleRate() const { return sampleRate_; }
    size_t windowSize() const { return windowSize_; }
    size_t hopSize() const { return hopSize_; }

    void setTuning(const theory::Tuning& tuning);
    const theory::Tuning& tuning() const { return tuning_; }

    void setA4(double a4) { a4_ = a4; }
    double a4() const { return a4_; }

    void setKoronCents(double koronCents) { koronCents_ = koronCents; }
    double koronCents() const { return koronCents_; }

    void setGateDb(double db) { onset_.setGateDb(db); }
    double gateDb() const { return onset_.gateDb(); }

    void setClarityThreshold(double th) { clarityThreshold_ = th; }
    double clarityThreshold() const { return clarityThreshold_; }

    void setLockedPosition(const std::string& posId);
    const std::string& lockedPosition() const { return lockedId_; }

    void setComputeSpectrum(bool enabled) { computeSpectrum_ = enabled; }

    void reset();

    // Feed arbitrary chunks of mono float audio in [-1, 1].
    // Calls callback or returns the latest Reading whenever a hop completes.
    std::vector<Reading> push(const float* samples, size_t n);

    // Bridge-placement check: compare measured middle frequency M against measured high H.
    // Threshold is ±4 cents by default.
    static BridgeCheckResult checkBridgePlacement(double middleFreq,
                                                  double highFreq,
                                                  double thresholdCents = 4.0);

private:
    Reading processWindow(const dsp::OnsetDetector::Result& onsetRes);
    std::vector<std::string> findNearestCandidates(double freq, double& bestTargetFreq) const;

    double sampleRate_ = 48000.0;
    size_t windowSize_ = 4096;
    size_t hopSize_ = 1024;
    double a4_ = 440.0;
    double koronCents_ = -50.0;
    double clarityThreshold_ = 0.80;
    bool computeSpectrum_ = true;

    theory::Tuning tuning_;
    std::string lockedId_;

    dsp::MpmDetector mpm_;
    dsp::YinDetector yin_;
    dsp::OnsetDetector onset_;
    dsp::BeatAnalyzer beat_;
    dsp::SpectrumAnalyzer spectrum_;

    std::vector<float> ring_;
    size_t ringPos_ = 0;
    size_t ringFilled_ = 0;
    size_t hopAccum_ = 0;

    std::deque<double> freqHistory_;
    std::deque<double> centsHistory_;
    double lastCarrierFreq_ = 0.0;
    double activeFundamentalHz_ = 0.0;
    bool activeFundamentalConfirmed_ = false;
    double decayEnvDb_ = -120.0;
    int pendingJumpCount_ = 0;
    double pendingJumpFreq_ = 0.0;
    Reading lastValidReading_;
    bool hasLastValid_ = false;
    int holdHopsRemaining_ = 0;
    int silentHops_ = 0;
    double startupFreq_ = 0.0;
    int startupCount_ = 0;
};

} // namespace kook
