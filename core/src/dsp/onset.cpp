#include "kook/dsp/onset.hpp"

#include <cmath>

namespace kook::dsp {

OnsetDetector::OnsetDetector(double sampleRate, double gateDb, double onsetRiseDb, double blankMs)
    : sampleRate_(sampleRate), gateDb_(gateDb), onsetRiseDb_(onsetRiseDb), blankMs_(blankMs) {}

void OnsetDetector::setSampleRate(double sr) {
    sampleRate_ = sr;
}

void OnsetDetector::reset() {
    prevRmsDb_ = -120.0;
    samplesUntilActive_ = 0.0;
    samplesSinceOnset_ = 1e9;
    initialized_ = false;
}

OnsetDetector::Result OnsetDetector::processHop(const float* samples, size_t n) {
    Result r;
    if (!samples || n == 0) return r;

    double sumSq = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double v = static_cast<double>(samples[i]);
        sumSq += v * v;
    }
    const double rms = std::sqrt(sumSq / static_cast<double>(n));
    r.rmsDb = (rms > 1e-6) ? (20.0 * std::log10(rms)) : -120.0;
    r.aboveGate = (r.rmsDb >= gateDb_);

    const double hopSamples = static_cast<double>(n);
    const double minRetriggerSamples = sampleRate_ * 0.08; // 80 ms debounce

    if (!initialized_) {
        prevRmsDb_ = r.rmsDb;
        initialized_ = true;
    } else {
        const double rise = r.rmsDb - prevRmsDb_;
        if (r.aboveGate && rise >= onsetRiseDb_ && samplesSinceOnset_ >= minRetriggerSamples) {
            r.onset = true;
            samplesSinceOnset_ = 0.0;
            samplesUntilActive_ = sampleRate_ * (blankMs_ / 1000.0);
        }
    }

    if (samplesUntilActive_ > 0.0) {
        r.inBlank = true;
        samplesUntilActive_ -= hopSamples;
        if (samplesUntilActive_ < 0.0) samplesUntilActive_ = 0.0;
    }

    samplesSinceOnset_ += hopSamples;
    // Fast attack, slower release envelope tracking for prevRmsDb
    if (r.rmsDb > prevRmsDb_) {
        prevRmsDb_ = 0.5 * prevRmsDb_ + 0.5 * r.rmsDb;
    } else {
        prevRmsDb_ = 0.75 * prevRmsDb_ + 0.25 * r.rmsDb;
    }
    if (r.onset) {
        prevRmsDb_ = r.rmsDb;
    }

    return r;
}

} // namespace kook::dsp
