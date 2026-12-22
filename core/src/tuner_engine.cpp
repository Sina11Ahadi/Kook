#include "kook/tuner_engine.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace kook {

namespace {
double medianOf(const std::deque<double>& dq) {
    if (dq.empty()) return 0.0;
    std::vector<double> tmp(dq.begin(), dq.end());
    std::sort(tmp.begin(), tmp.end());
    const size_t mid = tmp.size() / 2;
    if (tmp.size() % 2 == 1) return tmp[mid];
    return 0.5 * (tmp[mid - 1] + tmp[mid]);
}

bool nearOctave(double f1, double f2) {
    if (f1 <= 1.0 || f2 <= 1.0) return false;
    double ratio = f1 > f2 ? (f1 / f2) : (f2 / f1);
    return std::fabs(ratio - 2.0) < 0.12 || std::fabs(ratio - 4.0) < 0.2;
}
} // namespace

TunerEngine::TunerEngine(double sampleRate, size_t windowSize, size_t hopSize)
    : sampleRate_(sampleRate),
      windowSize_(windowSize),
      hopSize_(hopSize),
      tuning_(theory::SanturLayout::standard9Bridge()),
      mpm_(sampleRate, 60.0, 2000.0, 0.9),
      yin_(sampleRate, 60.0, 2000.0, 0.15),
      onset_(sampleRate, -50.0, 6.0, 40.0),
      beat_(sampleRate, 200.0, 2.0),
      spectrum_(windowSize, sampleRate),
      ring_(windowSize, 0.0) {}

void TunerEngine::setSampleRate(double sr) {
    sampleRate_ = sr;
    mpm_.setSampleRate(sr);
    yin_.setSampleRate(sr);
    onset_.setSampleRate(sr);
    beat_.setSampleRate(sr);
    spectrum_.setSampleRate(sr);
    reset();
}

void TunerEngine::setTuning(const theory::Tuning& tuning) {
    tuning_ = tuning;
    freqHistory_.clear();
    centsHistory_.clear();
}

void TunerEngine::setLockedPosition(const std::string& posId) {
    lockedId_ = posId;
    centsHistory_.clear();
}

void TunerEngine::reset() {
    std::fill(ring_.begin(), ring_.end(), 0.0f);
    ringPos_ = 0;
    ringFilled_ = 0;
    hopAccum_ = 0;
    freqHistory_.clear();
    centsHistory_.clear();
    lastCarrierFreq_ = 0.0;
    lastValidReading_ = Reading{};
    hasLastValid_ = false;
    holdHopsRemaining_ = 0;
    onset_.reset();
    beat_.reset();
}

std::vector<Reading> TunerEngine::push(const float* samples, size_t n) {
    std::vector<Reading> results;
    if (!samples || n == 0) return results;

    for (size_t i = 0; i < n; ++i) {
        ring_[ringPos_] = samples[i];
        ringPos_ = (ringPos_ + 1) % windowSize_;
        if (ringFilled_ < windowSize_) ++ringFilled_;
        ++hopAccum_;

        if (hopAccum_ >= hopSize_) {
            hopAccum_ = 0;
            // Contiguous view of the last hop
            std::vector<float> hop(hopSize_, 0.0f);
            for (size_t k = 0; k < hopSize_; ++k) {
                size_t idx = (ringPos_ + windowSize_ - hopSize_ + k) % windowSize_;
                hop[k] = ring_[idx];
            }
            auto onsetRes = onset_.processHop(hop.data(), hop.size());
            if (onsetRes.onset) {
                beat_.reset();
                freqHistory_.clear();
                centsHistory_.clear();
                holdHopsRemaining_ = 0;
            }
            beat_.push(hop.data(), hop.size());

            if (ringFilled_ >= windowSize_) {
                results.push_back(processWindow(onsetRes));
            }
        }
    }
    return results;
}

std::vector<std::string> TunerEngine::findNearestCandidates(double freq, double& bestTargetFreq) const {
    std::vector<std::string> candidates;
    if (!lockedId_.empty() && tuning_.layout().findPosition(lockedId_) != nullptr) {
        bestTargetFreq = tuning_.targetFrequency(lockedId_, a4_, koronCents_);
        candidates.push_back(lockedId_);
        return candidates;
    }

    double bestAbsCents = 1e9;
    bestTargetFreq = 0.0;
    std::string bestId;

    struct Item {
        std::string id;
        double targetFreq;
        double absCents;
    };
    std::vector<Item> items;
    items.reserve(tuning_.layout().positions().size());

    for (const auto& pos : tuning_.layout().positions()) {
        double tf = tuning_.targetFrequency(pos.id, a4_, koronCents_);
        double absC = std::fabs(1200.0 * std::log2(freq / tf));
        items.push_back({pos.id, tf, absC});
        if (absC < bestAbsCents) {
            bestAbsCents = absC;
            bestTargetFreq = tf;
            bestId = pos.id;
        }
    }

    if (bestId.empty()) return candidates;

    // Collect all positions sharing the same nominal pitch (e.g. L8/M1 and L9/M2)
    for (const auto& it : items) {
        if (std::fabs(1200.0 * std::log2(it.targetFreq / bestTargetFreq)) < 2.0) {
            candidates.push_back(it.id);
        }
    }
    return candidates;
}

Reading TunerEngine::processWindow(const dsp::OnsetDetector::Result& onsetRes) {
    Reading r;
    r.rmsDb = onsetRes.rmsDb;
    r.onset = onsetRes.onset;

    // Linearize ring buffer
    std::vector<float> win(windowSize_, 0.0f);
    for (size_t i = 0; i < windowSize_; ++i) {
        win[i] = ring_[(ringPos_ + i) % windowSize_];
    }

    if (computeSpectrum_) {
        r.spectrumDb = spectrum_.computeMagnitudeDb(win.data(), win.size());
    }

    const int maxHoldHops = static_cast<int>(std::ceil(1.5 * sampleRate_ / static_cast<double>(hopSize_)));

    if (!onsetRes.aboveGate || onsetRes.inBlank) {
        if (hasLastValid_ && holdHopsRemaining_ > 0 && !onsetRes.inBlank) {
            --holdHopsRemaining_;
            r = lastValidReading_;
            r.holding = true;
            r.rmsDb = onsetRes.rmsDb;
            r.onset = onsetRes.onset;
            if (computeSpectrum_) {
                r.spectrumDb = spectrum_.computeMagnitudeDb(win.data(), win.size());
            }
        }
        return r;
    }

    auto mpmEst = mpm_.detect(win.data(), win.size());
    auto yinEst = yin_.detect(win.data(), win.size());

    double chosenFreq = mpmEst.freq;
    double chosenClarity = mpmEst.clarity;

    if (mpmEst.clarity < clarityThreshold_ && yinEst.clarity >= 0.85) {
        chosenFreq = yinEst.freq;
        chosenClarity = yinEst.clarity;
    } else if (mpmEst.freq > 0.0 && yinEst.freq > 0.0 && nearOctave(mpmEst.freq, yinEst.freq)) {
        auto magLin = dsp::SpectrumAnalyzer::computeMagnitudeLinear(win.data(), win.size(), windowSize_);
        double sMpm = dsp::SpectrumAnalyzer::harmonicScore(magLin, sampleRate_, windowSize_, mpmEst.freq, 6);
        double sYin = dsp::SpectrumAnalyzer::harmonicScore(magLin, sampleRate_, windowSize_, yinEst.freq, 6);
        if (sYin > sMpm * 1.05) {
            chosenFreq = yinEst.freq;
            chosenClarity = std::max(mpmEst.clarity, yinEst.clarity);
        }
    }

    if (chosenFreq <= 0.0 || chosenClarity < clarityThreshold_) {
        if (hasLastValid_ && holdHopsRemaining_ > 0) {
            --holdHopsRemaining_;
            r = lastValidReading_;
            r.holding = true;
            r.rmsDb = onsetRes.rmsDb;
            if (computeSpectrum_) {
                r.spectrumDb = spectrum_.computeMagnitudeDb(win.data(), win.size());
            }
        }
        return r;
    }

    double targetFreq = 0.0;
    auto cands = findNearestCandidates(chosenFreq, targetFreq);
    if (cands.empty() || targetFreq <= 0.0) return r;

    const double rawCents = 1200.0 * std::log2(chosenFreq / targetFreq);

    // Reset smoothing on large pitch jumps (> 50 cents)
    if (!freqHistory_.empty()) {
        const double prevFreq = medianOf(freqHistory_);
        if (prevFreq > 1.0 && std::fabs(1200.0 * std::log2(chosenFreq / prevFreq)) > 50.0) {
            freqHistory_.clear();
            centsHistory_.clear();
        }
    }

    freqHistory_.push_back(chosenFreq);
    centsHistory_.push_back(rawCents);
    while (freqHistory_.size() > 5) freqHistory_.pop_front();
    while (centsHistory_.size() > 5) centsHistory_.pop_front();

    const double smoothFreq = medianOf(freqHistory_);
    const double smoothCents = medianOf(centsHistory_);
    lastCarrierFreq_ = smoothFreq;

    r.valid = true;
    r.holding = false;
    r.freq = smoothFreq;
    r.clarity = chosenClarity;
    r.candidateIds = std::move(cands);
    r.matchedId = r.candidateIds.front();
    r.targetFreq = targetFreq;
    r.cents = smoothCents;

    auto beatRes = beat_.analyze(smoothFreq);
    if (beatRes.valid) {
        r.beatHz = beatRes.beatHz;
        r.beatDepth = beatRes.depth;
        r.beatSpreadCents = beatRes.spreadCents;
    }

    lastValidReading_ = r;
    lastValidReading_.spectrumDb.clear();
    hasLastValid_ = true;
    holdHopsRemaining_ = maxHoldHops;

    return r;
}

BridgeCheckResult TunerEngine::checkBridgePlacement(double middleFreq,
                                                    double highFreq,
                                                    double thresholdCents) {
    BridgeCheckResult res;
    if (middleFreq <= 10.0 || highFreq <= 10.0) return res;

    // Octave error: positive when high is sharp relative to 2 * middle
    const double errCents = 1200.0 * std::log2(highFreq / (2.0 * middleFreq));
    res.octaveErrorCents = errCents;

    if (std::fabs(errCents) <= thresholdCents) {
        res.advice = BridgeAdvice::InPlace;
        res.messageEn = "Bridge placement is accurate.";
        res.messageFa = "محل خرک دقیق است.";
    } else if (errCents > 0.0) {
        res.advice = BridgeAdvice::MoveRight;
        res.messageEn = "High note is sharp: move bridge RIGHT (toward center), then retune middle.";
        res.messageFa = "پشت خرک زیر است: خرک را به راست (سمت وسط ساز) حرکت دهید و سیم سفید را دوباره کوک کنید.";
    } else {
        res.advice = BridgeAdvice::MoveLeft;
        res.messageEn = "High note is flat: move bridge LEFT (toward edge), then retune middle.";
        res.messageFa = "پشت خرک بم است: خرک را به چپ (سمت لبه ساز) حرکت دهید و سیم سفید را دوباره کوک کنید.";
    }
    return res;
}

} // namespace kook
