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

constexpr double kMinTonalProminence = 10.0;

bool isHarmonicRatio(double fNew, double fRef) {
    if (fNew <= 1.0 || fRef <= 1.0) return false;
    const double ratio = fNew / fRef;
    for (double m : {2.0, 3.0, 4.0, 0.5, 1.0 / 3.0}) {
        if (std::fabs(ratio - m) / m <= 0.12) return true;
    }
    return false;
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
    activeFundamentalHz_ = 0.0;
    activeFundamentalConfirmed_ = false;
    decayEnvDb_ = -120.0;
    pendingJumpCount_ = 0;
    pendingJumpFreq_ = 0.0;
    silentHops_ = 0;
    startupFreq_ = 0.0;
    startupCount_ = 0;
}

void TunerEngine::setLockedPosition(const std::string& posId) {
    lockedId_ = posId;
    centsHistory_.clear();
    freqHistory_.clear();
    activeFundamentalHz_ = 0.0;
    activeFundamentalConfirmed_ = false;
    decayEnvDb_ = -120.0;
    pendingJumpCount_ = 0;
    pendingJumpFreq_ = 0.0;
    silentHops_ = 0;
    startupFreq_ = 0.0;
    startupCount_ = 0;
}

void TunerEngine::reset() {
    std::fill(ring_.begin(), ring_.end(), 0.0f);
    ringPos_ = 0;
    ringFilled_ = 0;
    hopAccum_ = 0;
    freqHistory_.clear();
    centsHistory_.clear();
    lastCarrierFreq_ = 0.0;
    activeFundamentalHz_ = 0.0;
    activeFundamentalConfirmed_ = false;
    decayEnvDb_ = -120.0;
    pendingJumpCount_ = 0;
    pendingJumpFreq_ = 0.0;
    lastValidReading_ = Reading{};
    hasLastValid_ = false;
    holdHopsRemaining_ = 0;
    silentHops_ = 0;
    startupFreq_ = 0.0;
    startupCount_ = 0;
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
                activeFundamentalHz_ = 0.0;
                activeFundamentalConfirmed_ = false;
                decayEnvDb_ = -120.0;
                pendingJumpCount_ = 0;
                pendingJumpFreq_ = 0.0;
                holdHopsRemaining_ = 0;
                silentHops_ = 0;
                startupFreq_ = 0.0;
                startupCount_ = 0;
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

    auto clearTrackingState = [&]() {
        freqHistory_.clear();
        centsHistory_.clear();
        activeFundamentalHz_ = 0.0;
        activeFundamentalConfirmed_ = false;
        decayEnvDb_ = -120.0;
        pendingJumpCount_ = 0;
        pendingJumpFreq_ = 0.0;
        startupFreq_ = 0.0;
        startupCount_ = 0;
    };

    if (!onsetRes.aboveGate || onsetRes.inBlank) {
        if (!onsetRes.inBlank) {
            if (decayEnvDb_ > -100.0) {
                decayEnvDb_ -= 0.35;
            }
            ++silentHops_;
            if (silentHops_ >= 4) {
                clearTrackingState();
            }
        }
        if (hasLastValid_ && holdHopsRemaining_ > 0 && !onsetRes.inBlank) {
            --holdHopsRemaining_;
            r = lastValidReading_;
            r.holding = true;
            r.rmsDb = onsetRes.rmsDb;
            r.onset = onsetRes.onset;
            if (computeSpectrum_) {
                r.spectrumDb = spectrum_.computeMagnitudeDb(win.data(), win.size());
            }
        } else if (holdHopsRemaining_ <= 0 && !onsetRes.inBlank) {
            clearTrackingState();
        }
        return r;
    }

    const bool hasLock = (!lockedId_.empty() && tuning_.layout().findPosition(lockedId_) != nullptr);
    const double lockedTargetFreq = hasLock ? tuning_.targetFrequency(lockedId_, a4_, koronCents_) : 0.0;

    // Detect on the UNFILTERED window first so quiet single strings keep full SNR and
    // missing-fundamental periodicity from 2*f0 and 3*f0.
    auto mpmEst = mpm_.detect(win.data(), win.size());
    auto yinEst = yin_.detect(win.data(), win.size());

    auto magLin = dsp::SpectrumAnalyzer::computeMagnitudeLinear(win.data(), win.size(), windowSize_);

    double chosenFreq = mpmEst.freq;
    double chosenClarity = mpmEst.clarity;

    if (mpmEst.clarity < clarityThreshold_ && yinEst.clarity >= 0.85) {
        chosenFreq = yinEst.freq;
        chosenClarity = yinEst.clarity;
    } else if (mpmEst.freq > 0.0 && yinEst.freq > 0.0 && nearOctave(mpmEst.freq, yinEst.freq)) {
        double sMpm = dsp::SpectrumAnalyzer::harmonicScore(magLin, sampleRate_, windowSize_, mpmEst.freq, 6);
        double sYin = dsp::SpectrumAnalyzer::harmonicScore(magLin, sampleRate_, windowSize_, yinEst.freq, 6);
        if (sYin > sMpm * 1.05) {
            chosenFreq = yinEst.freq;
            chosenClarity = std::max(mpmEst.clarity, yinEst.clarity);
        }
    }

    // Subharmonic fundamental resolution: only run when the frame already has valid clarity
    // AND real context (locked target or established pitch history) so ambient low-frequency
    // energy can never pull a free-mode note downward. Never boosts clarity.
    if (chosenFreq > 0.0 && chosenClarity >= clarityThreshold_) {
        const double pEst = dsp::SpectrumAnalyzer::peakAround(magLin, sampleRate_, windowSize_, chosenFreq, 2);
        const double refHz = (activeFundamentalHz_ > 10.0)
                                 ? activeFundamentalHz_
                                 : (!freqHistory_.empty() ? medianOf(freqHistory_) : 0.0);
        if (pEst > 1e-6) {
            for (int k : {3, 2}) {
                const double fSub = chosenFreq / static_cast<double>(k);
                if (fSub < 120.0) continue;
                const bool lockContextOk = hasLock && lockedTargetFreq > 40.0 &&
                                           std::fabs(1200.0 * std::log2(fSub / lockedTargetFreq)) <= 150.0;
                const bool histContextOk = refHz > 10.0 &&
                                           std::fabs(1200.0 * std::log2(fSub / refHz)) <= 60.0;
                if (!lockContextOk && !histContextOk) continue;

                const double pSub = dsp::SpectrumAnalyzer::peakAround(magLin, sampleRate_, windowSize_, fSub, 2);
                const double floorSub = dsp::SpectrumAnalyzer::localNoiseFloor(magLin, sampleRate_, windowSize_, fSub);
                const double floorMult = lockContextOk ? 4.0 : 5.0;
                if (pSub <= floorMult * floorSub || pSub < 0.08 * pEst) continue;

                // Confirm either strong fundamental (slightly relaxed when locked to target)
                // OR supporting non-divisor harmonic.
                bool confirmed = (lockContextOk && pSub >= 0.14 * pEst) || (pSub >= 0.22 * pEst);
                if (!confirmed) {
                    const double fSupport = (k == 2) ? (3.0 * fSub) : (2.0 * fSub);
                    if (fSupport < sampleRate_ * 0.46) {
                        const double pSup = dsp::SpectrumAnalyzer::peakAround(magLin, sampleRate_, windowSize_, fSupport, 2);
                        const double floorSup = dsp::SpectrumAnalyzer::localNoiseFloor(magLin, sampleRate_, windowSize_, fSupport);
                        confirmed = (pSup > 3.0 * floorSup && pSup >= 0.08 * pEst);
                    }
                }
                if (confirmed) {
                    chosenFreq = dsp::refineFundamentalDtft(win.data(), win.size(), sampleRate_, fSub, 20.0, 0.05);
                    break;
                }
            }
        }
    }

    // Conditional zero-phase low-pass fallback: only run when locked to a position, clarity
    // is already valid, and the unfiltered estimate landed near 2x/3x of the target.
    if (hasLock && lockedTargetFreq > 40.0 && chosenFreq > 0.0 && chosenClarity >= clarityThreshold_) {
        bool nearUpperHarmonic = false;
        const double ratio = chosenFreq / lockedTargetFreq;
        for (double m : {2.0, 3.0}) {
            if (std::fabs(ratio - m) / m <= 0.12) {
                nearUpperHarmonic = true;
                break;
            }
        }

        if (nearUpperHarmonic) {
            std::vector<float> lpWin = win;
            dsp::SpectrumAnalyzer::lowPassZeroPhase(lpWin, sampleRate_, 1.55 * lockedTargetFreq);
            auto lpMpm = mpm_.detect(lpWin.data(), lpWin.size());
            auto lpYin = yin_.detect(lpWin.data(), lpWin.size());
            double lpFreq = lpMpm.freq;
            double lpClarity = lpMpm.clarity;
            if (lpMpm.clarity < clarityThreshold_ && lpYin.clarity >= 0.85) {
                lpFreq = lpYin.freq;
                lpClarity = lpYin.clarity;
            }
            if (lpFreq > 0.0 && lpClarity >= clarityThreshold_ &&
                std::fabs(1200.0 * std::log2(lpFreq / lockedTargetFreq)) <= 150.0 &&
                dsp::SpectrumAnalyzer::peakAround(magLin, sampleRate_, windowSize_, lpFreq, 2) >
                    2.2 * dsp::SpectrumAnalyzer::localNoiseFloor(magLin, sampleRate_, windowSize_, lpFreq)) {
                chosenFreq = lpFreq;
                chosenClarity = lpClarity;
            }
        }
    }

    // Intra-strike harmonic lock: if we already established a stable fundamental since the
    // last onset and a valid-clarity estimate jumps near 2x, 3x, 4x, or 0.5x of it, stay
    // locked on the original fundamental (or track f_k / (k * stretch) if f0 vanished into
    // the noise floor during the same decaying strike).
    if (activeFundamentalHz_ > 10.0 && chosenFreq > 0.0 && chosenClarity >= clarityThreshold_) {
        const double ratio = chosenFreq / activeFundamentalHz_;
        double matchedMul = 0.0;
        for (double m : {2.0, 3.0, 4.0, 0.5}) {
            if (std::fabs(ratio - m) / m <= 0.07) {
                matchedMul = m;
                break;
            }
        }
        if (matchedMul > 0.0) {
            const double pFund = dsp::SpectrumAnalyzer::peakAround(magLin, sampleRate_, windowSize_, activeFundamentalHz_, 2);
            const double floorFund = dsp::SpectrumAnalyzer::localNoiseFloor(magLin, sampleRate_, windowSize_, activeFundamentalHz_);
            const double pChosen = dsp::SpectrumAnalyzer::peakAround(magLin, sampleRate_, windowSize_, chosenFreq, 2);
            if (pFund > 3.5 * floorFund && pFund >= 0.04 * pChosen) {
                chosenFreq = dsp::refineFundamentalDtft(win.data(), win.size(), sampleRate_, activeFundamentalHz_, 25.0, 0.03);
            } else if ((matchedMul == 2.0 || matchedMul == 3.0) &&
                       activeFundamentalConfirmed_ &&
                       onsetRes.rmsDb <= decayEnvDb_ + 4.0 &&
                       std::fabs(1200.0 * std::log2(chosenFreq / (matchedMul * activeFundamentalHz_))) <= 35.0) {
                const double fk = dsp::refineFundamentalDtft(win.data(), win.size(), sampleRate_, chosenFreq, 15.0, 0.0);
                constexpr double kSanturB = 1e-4;
                const double stretch = std::sqrt((1.0 + kSanturB * matchedMul * matchedMul) / (1.0 + kSanturB));
                chosenFreq = fk / (matchedMul * stretch);
            }
        }
    }

    auto rejectFrame = [&]() -> Reading {
        if (decayEnvDb_ > -100.0) {
            decayEnvDb_ -= 0.35;
        }
        ++silentHops_;
        if (silentHops_ >= 4) {
            clearTrackingState();
        }
        if (hasLastValid_ && holdHopsRemaining_ > 0) {
            --holdHopsRemaining_;
            r = lastValidReading_;
            r.holding = true;
            r.rmsDb = onsetRes.rmsDb;
            if (computeSpectrum_) {
                r.spectrumDb = spectrum_.computeMagnitudeDb(win.data(), win.size());
            }
        } else if (holdHopsRemaining_ <= 0) {
            clearTrackingState();
        }
        return r;
    };

    if (chosenFreq <= 0.0 || chosenClarity < clarityThreshold_) {
        return rejectFrame();
    }

    // Tonal-prominence gate: require at least one of the first 3 harmonics to stand >= 10x
    // (~20 dB) above the local spectral noise floor so ambient noise and knocks are rejected.
    double maxProminence = 0.0;
    for (int h = 1; h <= 3; ++h) {
        const double fh = chosenFreq * static_cast<double>(h);
        if (fh >= 0.46 * sampleRate_) break;
        const double peak = dsp::SpectrumAnalyzer::peakAround(magLin, sampleRate_, windowSize_, fh, 2);
        const double floor = dsp::SpectrumAnalyzer::localNoiseFloor(magLin, sampleRate_, windowSize_, fh);
        if (floor > 0.0) {
            maxProminence = std::max(maxProminence, peak / floor);
        }
    }
    if (maxProminence < kMinTonalProminence) {
        return rejectFrame();
    }

    silentHops_ = 0;

    // Outlier rejection: require 3 consecutive agreeing frames only for harmonic/subharmonic
    // jumps (2x, 3x, 4x, 0.5x, 1/3x) without an onset. Non-harmonic pitch changes (e.g. peg
    // adjustments or detuned single strings) reset history immediately.
    if (!freqHistory_.empty()) {
        const double prevFreq = medianOf(freqHistory_);
        if (prevFreq > 1.0 && std::fabs(1200.0 * std::log2(chosenFreq / prevFreq)) > 50.0) {
            if (isHarmonicRatio(chosenFreq, prevFreq)) {
                if (pendingJumpCount_ > 0 && pendingJumpFreq_ > 1.0 &&
                    std::fabs(1200.0 * std::log2(chosenFreq / pendingJumpFreq_)) <= 50.0) {
                    ++pendingJumpCount_;
                } else {
                    pendingJumpFreq_ = chosenFreq;
                    pendingJumpCount_ = 1;
                }
                if (pendingJumpCount_ < 3) {
                    if (hasLastValid_) {
                        r = lastValidReading_;
                        r.holding = true;
                        r.rmsDb = onsetRes.rmsDb;
                        if (computeSpectrum_) {
                            r.spectrumDb = spectrum_.computeMagnitudeDb(win.data(), win.size());
                        }
                    }
                    return r;
                }
            }
            clearTrackingState();
        } else {
            pendingJumpCount_ = 0;
            pendingJumpFreq_ = 0.0;
        }
    }

    // Start-up confirmation: require 2 consecutive agreeing frames (within 35 cents) before
    // accepting a brand-new note so brief ambient transients cannot assign a note.
    if (freqHistory_.empty()) {
        if (startupCount_ > 0 && startupFreq_ > 1.0 &&
            std::fabs(1200.0 * std::log2(chosenFreq / startupFreq_)) <= 35.0) {
            ++startupCount_;
        } else {
            startupFreq_ = chosenFreq;
            startupCount_ = 1;
        }
        if (startupCount_ < 2) {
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
    }
    startupCount_ = 0;

    // Refine onto the true fundamental on the unfiltered window only when the fundamental
    // stands clearly above the local noise floor so missing-fundamental single strings never
    // wander onto noise.
    if (dsp::SpectrumAnalyzer::peakAround(magLin, sampleRate_, windowSize_, chosenFreq, 2) >
        3.0 * dsp::SpectrumAnalyzer::localNoiseFloor(magLin, sampleRate_, windowSize_, chosenFreq)) {
        chosenFreq = dsp::refineFundamentalDtft(win.data(), win.size(), sampleRate_, chosenFreq, 12.0, 0.05);
    }

    double targetFreq = 0.0;
    auto cands = findNearestCandidates(chosenFreq, targetFreq);
    if (cands.empty() || targetFreq <= 0.0) return r;

    const double rawCents = 1200.0 * std::log2(chosenFreq / targetFreq);

    freqHistory_.push_back(chosenFreq);
    centsHistory_.push_back(rawCents);
    while (freqHistory_.size() > 5) freqHistory_.pop_front();
    while (centsHistory_.size() > 5) centsHistory_.pop_front();

    const double smoothFreq = medianOf(freqHistory_);
    const double smoothCents = medianOf(centsHistory_);
    lastCarrierFreq_ = smoothFreq;
    if (decayEnvDb_ < -100.0) {
        decayEnvDb_ = onsetRes.rmsDb;
    } else {
        decayEnvDb_ = std::max(onsetRes.rmsDb, decayEnvDb_ - 0.35);
    }
    if (freqHistory_.size() >= 2) {
        activeFundamentalHz_ = smoothFreq;
        if (dsp::SpectrumAnalyzer::peakAround(magLin, sampleRate_, windowSize_, smoothFreq, 2) >
            3.5 * dsp::SpectrumAnalyzer::localNoiseFloor(magLin, sampleRate_, windowSize_, smoothFreq)) {
            activeFundamentalConfirmed_ = true;
        }
    }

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
