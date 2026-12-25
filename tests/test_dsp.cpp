#include "check.hpp"

#include "kook/dsp/beat_analyzer.hpp"
#include "kook/dsp/mpm.hpp"
#include "kook/dsp/yin.hpp"
#include "kook/theory/presets.hpp"
#include "kook/tuner_engine.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>

namespace {

constexpr double kPi = 3.14159265358979323846;

// Generates a realistic synthetic santur strike:
// - 4 strings (optionally detuned by spreadHz total across pairs, or symmetric cents)
// - fundamental + 8 harmonics with slight inharmonicity B = 1e-4
// - exponential decay
// - 30 ms noisy hammer attack
// - white noise floor at -40 dB
std::vector<float> synthesizeSanturStrike(double baseFreq,
                                          double sampleRate,
                                          double durationSec,
                                          double decaySec,
                                          const std::vector<double>& stringFreqOffsetsHz,
                                          double noiseDb = -40.0,
                                          uint32_t seed = 42) {
    const size_t n = static_cast<size_t>(durationSec * sampleRate);
    std::vector<float> buf(n, 0.0f);
    std::mt19937 rng(seed);
    std::normal_distribution<double> gauss(0.0, 1.0);

    const double B = 1e-4;
    const double noiseAmp = std::pow(10.0, noiseDb / 20.0);
    const size_t attackSamples = static_cast<size_t>(0.030 * sampleRate);
    const size_t numStrings = stringFreqOffsetsHz.size();

    for (size_t i = 0; i < n; ++i) {
        const double t = static_cast<double>(i) / sampleRate;
        const double env = std::exp(-t / decaySec);
        const double attackFade = (i < static_cast<size_t>(0.002 * sampleRate))
                                      ? static_cast<double>(i) / (0.002 * sampleRate)
                                      : 1.0;

        double sample = 0.0;
        for (size_t s = 0; s < numStrings; ++s) {
            const double f0 = baseFreq + stringFreqOffsetsHz[s];
            for (int h = 1; h <= 8; ++h) {
                const double fh = f0 * h * std::sqrt(1.0 + B * h * h);
                if (fh >= sampleRate * 0.45) break;
                const double hAmp = (1.0 / std::pow(static_cast<double>(h), 1.15)) *
                                    std::exp(-t * (h - 1) * 1.1 / decaySec);
                sample += hAmp * std::sin(2.0 * kPi * fh * t);
            }
        }
        sample *= (0.45 / static_cast<double>(numStrings)) * env * attackFade;

        // 30 ms noisy hammer attack transient
        if (i < attackSamples) {
            const double aEnv = 1.0 - static_cast<double>(i) / static_cast<double>(attackSamples);
            sample += 0.15 * aEnv * gauss(rng);
        }

        // Background noise
        sample += noiseAmp * gauss(rng);
        buf[i] = static_cast<float>(sample);
    }

    return buf;
}

double centsError(double measured, double expected) {
    return 1200.0 * std::log2(measured / expected);
}

} // namespace

int main() {
    kook::test::Context ctx;
    const double sr = 48000.0;

    // 1. Pitch accuracy across santur range (160..1400 Hz) incl. koron targets
    const double testFreqs[] = {
        164.8138, // E3 (L1)
        220.0000, // A3 (L4)
        213.7372, // A3 koron (-50c)
        293.6648, // D4 (L7)
        427.4744, // A4 koron (M4 in Shur G)
        440.0000, // A4 (M4)
        659.2551, // E5 (M8 / H1)
        880.0000, // A5 (H4)
        1396.9129 // F6 (H9)
    };

    kook::dsp::MpmDetector mpm(sr);
    kook::dsp::YinDetector yin(sr);

    for (size_t idx = 0; idx < sizeof(testFreqs) / sizeof(testFreqs[0]); ++idx) {
        double f = testFreqs[idx];
        auto sig = synthesizeSanturStrike(f, sr, 1.0, 1.2, {0.0, 0.0, 0.0, 0.0}, -40.0, 100 + static_cast<uint32_t>(idx));
        // Take a 4096-sample sustain window starting at 80 ms (well past 30 ms attack)
        const size_t start = static_cast<size_t>(0.080 * sr);
        auto estMpm = mpm.detect(sig.data() + start, 4096);
        auto estYin = yin.detect(sig.data() + start, 4096);

        KOOK_CHECK(ctx, estMpm.clarity >= 0.8);
        double errMpm = std::fabs(centsError(estMpm.freq, f));
        double errYin = std::fabs(centsError(estYin.freq, f));
        if (errMpm > 1.0) {
            ctx.fail(__FILE__, __LINE__, "MPM error too high at " + std::to_string(f) +
                     " Hz: got " + std::to_string(estMpm.freq) +
                     " Hz (" + std::to_string(errMpm) + " cents)");
        }
        ++ctx.checks;
        if (errYin > 2.0) {
            ctx.fail(__FILE__, __LINE__, "YIN error too high at " + std::to_string(f) +
                     " Hz: got " + std::to_string(estYin.freq) +
                     " Hz (" + std::to_string(errYin) + " cents)");
        }
        ++ctx.checks;
    }

    // 2. Full TunerEngine test with silence -> strike -> sustain -> koron matching
    {
        auto shurG = kook::theory::findPreset("shur-g");
        KOOK_CHECK(ctx, shurG != nullptr);
        kook::TunerEngine engine(sr, 4096, 1024);
        engine.setTuning(shurG->buildTuning());
        engine.setComputeSpectrum(false);

        // 0.2 s silence + 1.5 s A4 koron strike (M4 in Shur G)
        std::vector<float> stream(static_cast<size_t>(0.2 * sr), 0.0f);
        auto strike = synthesizeSanturStrike(427.4744, sr, 1.5, 1.2, {0.0, 0.0, 0.0, 0.0}, -40.0, 7);
        stream.insert(stream.end(), strike.begin(), strike.end());

        auto readings = engine.push(stream.data(), stream.size());
        bool foundValid = false;
        double lastFreq = 0.0;
        double lastCents = 999.0;
        std::string lastId;
        for (const auto& r : readings) {
            if (r.valid && !r.holding) {
                foundValid = true;
                lastFreq = r.freq;
                lastCents = r.cents;
                lastId = r.matchedId;
            }
        }
        KOOK_CHECK(ctx, foundValid);
        KOOK_CHECK_EQ(ctx, lastId, std::string("M4"));
        KOOK_CHECK_NEAR(ctx, centsError(lastFreq, 427.4744), 0.0, 1.0);
        KOOK_CHECK_NEAR(ctx, lastCents, 0.0, 1.0);
    }

    // 3. Ambiguous position candidates: E4 is shared by L8 and M1 in Mahur C
    {
        auto mahurC = kook::theory::findPreset("mahur-c");
        kook::TunerEngine engine(sr, 4096, 1024);
        engine.setTuning(mahurC->buildTuning());
        engine.setComputeSpectrum(false);

        std::vector<float> stream(static_cast<size_t>(0.15 * sr), 0.0f);
        auto strike = synthesizeSanturStrike(329.6276, sr, 0.8, 1.2, {0.0, 0.0, 0.0, 0.0}, -40.0, 13);
        stream.insert(stream.end(), strike.begin(), strike.end());

        auto readings = engine.push(stream.data(), stream.size());
        size_t maxCands = 0;
        for (const auto& r : readings) {
            if (r.valid && r.candidateIds.size() > maxCands) {
                maxCands = r.candidateIds.size();
            }
        }
        KOOK_CHECK_EQ(ctx, maxCands, 2u);
    }

    // 4. Beat analyzer tests: two pairs detuned by 1.5, 3.0, and 5.0 Hz
    const double beatRates[] = {1.5, 3.0, 5.0};
    for (size_t i = 0; i < sizeof(beatRates) / sizeof(beatRates[0]); ++i) {
        double targetBeat = beatRates[i];
        // Pair of strings at f0 and f0 + targetBeat (4 strings total = 2 + 2)
        auto sig = synthesizeSanturStrike(440.0, sr, 2.0, 1.8,
                                          {0.0, 0.0, targetBeat, targetBeat}, -45.0,
                                          200 + static_cast<uint32_t>(i));
        kook::dsp::BeatAnalyzer ba(sr);
        ba.push(sig.data(), sig.size());
        auto res = ba.analyze(440.0);
        KOOK_CHECK(ctx, res.valid);
        double relErr = std::fabs(res.beatHz - targetBeat) / targetBeat;
        if (relErr > 0.15) {
            ctx.fail(__FILE__, __LINE__, "Beat rate error too high for " +
                     std::to_string(targetBeat) + " Hz: got " +
                     std::to_string(res.beatHz) + " Hz");
        }
        ++ctx.checks;
    }

    // 5. Bridge placement check
    {
        auto ok = kook::TunerEngine::checkBridgePlacement(440.0, 880.5);
        KOOK_CHECK_EQ(ctx, static_cast<int>(ok.advice), static_cast<int>(kook::BridgeAdvice::InPlace));

        auto sharp = kook::TunerEngine::checkBridgePlacement(440.0, 880.0 * std::pow(2.0, 10.0 / 1200.0));
        KOOK_CHECK_EQ(ctx, static_cast<int>(sharp.advice), static_cast<int>(kook::BridgeAdvice::MoveRight));

        auto flat = kook::TunerEngine::checkBridgePlacement(440.0, 880.0 * std::pow(2.0, -10.0 / 1200.0));
        KOOK_CHECK_EQ(ctx, static_cast<int>(flat.advice), static_cast<int>(kook::BridgeAdvice::MoveLeft));
    }

    // 6. Harmonic-dominance lock tests (2nd and 3rd harmonic growing to 2.5x fundamental during sustain)
    auto makeDominantHarmonicStream = [&](double f0, int dominantHarmonic, double durationSec) {
        const size_t sil = static_cast<size_t>(0.15 * sr);
        const size_t n = static_cast<size_t>(durationSec * sr);
        std::vector<float> stream(sil + n, 0.0f);
        std::mt19937 rng(777 + static_cast<uint32_t>(dominantHarmonic));
        std::normal_distribution<double> gauss(0.0, 1.0);
        const double noiseAmp = std::pow(10.0, -40.0 / 20.0);
        const double B = 1e-4;
        for (size_t i = 0; i < n; ++i) {
            const double t = static_cast<double>(i) / sr;
            const double progress = std::min(1.0, t / 0.8);
            const double fundAmp = 1.0 - 0.55 * progress; // decays from 1.0 -> 0.45
            const double domAmp = 0.5 + 2.0 * progress;   // grows from 0.5 -> 2.5x initial
            const double env = std::exp(-t / 2.2);
            double s = 0.0;
            for (int h = 1; h <= 6; ++h) {
                const double fh = f0 * h * std::sqrt(1.0 + B * h * h);
                if (fh >= sr * 0.45) break;
                double amp = (h == 1) ? fundAmp
                           : (h == dominantHarmonic ? domAmp : (0.35 / h));
                s += amp * std::sin(2.0 * kPi * fh * t);
            }
            s *= 0.14 * env;
            s += noiseAmp * gauss(rng);
            stream[sil + i] = static_cast<float>(s);
        }
        return stream;
    };

    for (int domH : {2, 3}) {
        for (bool locked : {false, true}) {
            auto mahurC = kook::theory::findPreset("mahur-c");
            kook::TunerEngine engine(sr, 4096, 1024);
            engine.setTuning(mahurC->buildTuning());
            engine.setComputeSpectrum(false);
            if (locked) {
                engine.setLockedPosition("L4"); // A3 = 220 Hz
            }
            const double f0 = 220.0;
            auto stream = makeDominantHarmonicStream(f0, domH, 1.3);
            auto readings = engine.push(stream.data(), stream.size());
            int validCount = 0;
            double maxErr = 0.0;
            for (const auto& r : readings) {
                if (r.valid && !r.holding) {
                    ++validCount;
                    double err = std::fabs(centsError(r.freq, f0));
                    if (err > maxErr) maxErr = err;
                }
            }
            KOOK_CHECK(ctx, validCount >= 10);
            if (maxErr > 3.0) {
                ctx.fail(__FILE__, __LINE__,
                         "Harmonic jump with dominant h=" + std::to_string(domH) +
                         (locked ? " (locked)" : " (free)") +
                         ": max error = " + std::to_string(maxErr) + " cents");
            }
            ++ctx.checks;
        }
    }

    // 7. True high-register guard: H4 (880 Hz) and H9 (1396.9 Hz) must not be pulled down an octave
    for (const auto& tc : std::vector<std::pair<std::string, double>>{{"H4", 880.0}, {"H9", 1396.9129}}) {
        auto mahurC = kook::theory::findPreset("mahur-c");
        kook::TunerEngine engine(sr, 4096, 1024);
        engine.setTuning(mahurC->buildTuning());
        engine.setComputeSpectrum(false);
        engine.setLockedPosition(tc.first);

        std::vector<float> stream(static_cast<size_t>(0.15 * sr), 0.0f);
        auto strike = synthesizeSanturStrike(tc.second, sr, 0.9, 1.2, {0.0, 0.0, 0.0, 0.0}, -40.0, 313);
        stream.insert(stream.end(), strike.begin(), strike.end());

        auto readings = engine.push(stream.data(), stream.size());
        int validCount = 0;
        double maxErr = 0.0;
        for (const auto& r : readings) {
            if (r.valid && !r.holding) {
                ++validCount;
                double err = std::fabs(centsError(r.freq, tc.second));
                if (err > maxErr) maxErr = err;
            }
        }
        KOOK_CHECK(ctx, validCount >= 5);
        KOOK_CHECK_NEAR(ctx, maxErr, 0.0, 1.5);
    }

    // 8. Quiet single-string tuning sensitivity & responsiveness tests
    //    Models a softly plucked single string captured on a laptop mic:
    //    - 1 string (no unison pair reinforcement)
    //    - fundamental attenuated by -10 dB relative to 2*f0
    //    - harmonics h=1..6 with B = 1e-4
    //    - faster decay (0.45 s), quiet RMS (~-30 dBFS)
    //    - -46 dB background noise floor
    auto synthesizeQuietSingleString = [&](double f0,
                                           double durationSec,
                                           double noiseDb = -46.0,
                                           uint32_t seed = 900) {
        const size_t n = static_cast<size_t>(durationSec * sr);
        std::vector<float> buf(n, 0.0f);
        std::mt19937 rng(seed);
        std::normal_distribution<double> gauss(0.0, 1.0);
        const double noiseAmp = std::pow(10.0, noiseDb / 20.0);
        const double B = 1e-4;
        const double decaySec = 0.45;
        const size_t attackSamples = static_cast<size_t>(0.015 * sr);

        for (size_t i = 0; i < n; ++i) {
            const double t = static_cast<double>(i) / sr;
            const double env = std::exp(-t / decaySec);
            const double attackFade = (i < static_cast<size_t>(0.002 * sr))
                                          ? static_cast<double>(i) / (0.002 * sr)
                                          : 1.0;
            double s = 0.0;
            for (int h = 1; h <= 6; ++h) {
                const double fh = f0 * h * std::sqrt(1.0 + B * h * h);
                if (fh >= sr * 0.45) break;
                // Fundamental attenuated by -10 dB (~0.316x) relative to h=2
                double hAmp = (h == 1) ? 0.316 : (1.0 / (static_cast<double>(h) * 0.5));
                hAmp *= std::exp(-t * (h - 1) * 0.9 / decaySec);
                s += hAmp * std::sin(2.0 * kPi * fh * t);
            }
            // Scale so initial RMS is around -30 dBFS (~0.0316)
            s *= 0.042 * env * attackFade;
            if (i < attackSamples) {
                const double aEnv = 1.0 - static_cast<double>(i) / static_cast<double>(attackSamples);
                s += 0.02 * aEnv * gauss(rng);
            }
            s += noiseAmp * gauss(rng);
            buf[i] = static_cast<float>(s);
        }
        return buf;
    };

    // 8a. Quiet single string on L1 (164.8138 Hz) and L4 (220.0 Hz), locked and free
    for (const auto& tc : std::vector<std::pair<std::string, double>>{{"L1", 164.8138}, {"L4", 220.0}}) {
        for (bool locked : {false, true}) {
            auto mahurC = kook::theory::findPreset("mahur-c");
            kook::TunerEngine engine(sr, 4096, 1024);
            engine.setTuning(mahurC->buildTuning());
            engine.setComputeSpectrum(false);
            if (locked) {
                engine.setLockedPosition(tc.first);
            }

            std::vector<float> stream(static_cast<size_t>(0.15 * sr), 0.0f);
            auto pluck = synthesizeQuietSingleString(tc.second, 0.55, -46.0, locked ? 901 : 902);
            stream.insert(stream.end(), pluck.begin(), pluck.end());

            auto readings = engine.push(stream.data(), stream.size());
            int validCount = 0;
            std::vector<double> errs;
            double lastFreq = 0.0;
            for (const auto& r : readings) {
                if (r.valid && !r.holding) {
                    ++validCount;
                    errs.push_back(std::fabs(centsError(r.freq, tc.second)));
                    lastFreq = r.freq;
                }
            }
            KOOK_CHECK(ctx, validCount >= 6);
            if (!errs.empty()) {
                std::sort(errs.begin(), errs.end());
                const double medErr = errs[errs.size() / 2];
                const double finalErr = std::fabs(centsError(lastFreq, tc.second));
                if (medErr > 2.0 || finalErr > 2.0) {
                    ctx.fail(__FILE__, __LINE__,
                             "Quiet single-string error too high for " + tc.first +
                             (locked ? " (locked)" : " (free)") +
                             ": med=" + std::to_string(medErr) +
                             "c final=" + std::to_string(finalErr) + "c");
                }
                ++ctx.checks;
            }
        }
    }

    // 8b. Peg-tuning sequence while locked to L4 (220.0 Hz):
    //     3 quiet single-string plucks separated by 0.15 s of -58 dB room noise
    //     at 250.0 Hz (+221c), 227.76 Hz (+60c), and 220.0 Hz (0c).
    {
        auto mahurC = kook::theory::findPreset("mahur-c");
        kook::TunerEngine engine(sr, 4096, 1024);
        engine.setTuning(mahurC->buildTuning());
        engine.setComputeSpectrum(false);
        engine.setLockedPosition("L4");

        const double seqFreqs[] = {250.0, 227.76, 220.0};
        std::mt19937 rngPause(950);
        std::normal_distribution<double> gaussPause(0.0, 1.0);
        const double pauseNoiseAmp = std::pow(10.0, -58.0 / 20.0);

        for (size_t s = 0; s < 3; ++s) {
            std::vector<float> pause(static_cast<size_t>(0.15 * sr), 0.0f);
            for (auto& v : pause) v = static_cast<float>(pauseNoiseAmp * gaussPause(rngPause));
            engine.push(pause.data(), pause.size());

            auto pluck = synthesizeQuietSingleString(seqFreqs[s], 0.55, -46.0, 960 + static_cast<uint32_t>(s));
            auto readings = engine.push(pluck.data(), pluck.size());

            int validCount = 0;
            std::vector<double> errs;
            for (const auto& r : readings) {
                if (r.valid && !r.holding) {
                    ++validCount;
                    errs.push_back(std::fabs(centsError(r.freq, seqFreqs[s])));
                }
            }
            KOOK_CHECK(ctx, validCount >= 4);
            if (!errs.empty()) {
                std::sort(errs.begin(), errs.end());
                const double medErr = errs[errs.size() / 2];
                if (medErr > 2.5) {
                    ctx.fail(__FILE__, __LINE__,
                             "Peg-tuning sequence step " + std::to_string(s) +
                             " (" + std::to_string(seqFreqs[s]) + " Hz) error too high: med=" +
                             std::to_string(medErr) + "c");
                }
                ++ctx.checks;
            }
        }
    }

    // 9. Ambient robustness & no spurious downward jumps
    {
        auto mahurC = kook::theory::findPreset("mahur-c");
        KOOK_CHECK(ctx, mahurC != nullptr);
        const auto tuning = mahurC->buildTuning();

        // 9a. White noise at ~-35 dBFS RMS for 1.5 s (free and locked to L4)
        for (bool locked : {false, true}) {
            kook::TunerEngine engine(sr, 4096, 1024);
            engine.setTuning(tuning);
            engine.setComputeSpectrum(false);
            if (locked) engine.setLockedPosition("L4");

            std::mt19937 rng(1001);
            std::normal_distribution<double> gauss(0.0, 1.0);
            const size_t n = static_cast<size_t>(1.5 * sr);
            std::vector<float> buf(n, 0.0f);
            for (size_t i = 0; i < n; ++i) buf[i] = static_cast<float>(0.0178 * gauss(rng));

            auto readings = engine.push(buf.data(), buf.size());
            int falseValid = 0;
            for (const auto& r : readings) {
                if (r.valid && !r.holding) ++falseValid;
            }
            if (falseValid != 0) {
                ctx.fail(__FILE__, __LINE__,
                         std::string("White noise produced ") + std::to_string(falseValid) +
                         " valid readings" + (locked ? " (locked)" : " (free)"));
            }
            ++ctx.checks;
        }

        // 9b. Brown/rumble noise normalized to -35 dBFS RMS for 1.5 s (free and locked to L4)
        for (bool locked : {false, true}) {
            kook::TunerEngine engine(sr, 4096, 1024);
            engine.setTuning(tuning);
            engine.setComputeSpectrum(false);
            if (locked) engine.setLockedPosition("L4");

            std::mt19937 rng(1002);
            std::normal_distribution<double> gauss(0.0, 1.0);
            const size_t n = static_cast<size_t>(1.5 * sr);
            std::vector<float> buf(n, 0.0f);
            double y = 0.0;
            double sumSq = 0.0;
            for (size_t i = 0; i < n; ++i) {
                y = 0.995 * y + gauss(rng) * 0.1;
                buf[i] = static_cast<float>(y);
                sumSq += y * y;
            }
            const double rms = std::sqrt(sumSq / static_cast<double>(n));
            const double targetRms = std::pow(10.0, -35.0 / 20.0);
            const double scale = (rms > 1e-9) ? (targetRms / rms) : 0.0;
            for (auto& v : buf) v = static_cast<float>(v * scale);

            auto readings = engine.push(buf.data(), buf.size());
            int falseValid = 0;
            for (const auto& r : readings) {
                if (r.valid && !r.holding) ++falseValid;
            }
            if (falseValid != 0) {
                ctx.fail(__FILE__, __LINE__,
                         std::string("Brown noise produced ") + std::to_string(falseValid) +
                         " valid readings" + (locked ? " (locked)" : " (free)"));
            }
            ++ctx.checks;
        }

        // 9c. 5 impulsive knocks (40 ms decaying white noise bursts, peak 0.2, tau=10 ms)
        //     separated by 0.3 s of -60 dB noise (free and locked to L4)
        for (bool locked : {false, true}) {
            kook::TunerEngine engine(sr, 4096, 1024);
            engine.setTuning(tuning);
            engine.setComputeSpectrum(false);
            if (locked) engine.setLockedPosition("L4");

            std::mt19937 rng(1003);
            std::normal_distribution<double> gauss(0.0, 1.0);
            const double floorAmp = std::pow(10.0, -60.0 / 20.0);
            const size_t gapLen = static_cast<size_t>(0.3 * sr);
            const size_t burstLen = static_cast<size_t>(0.04 * sr);
            std::vector<float> buf;
            buf.reserve(5 * (burstLen + gapLen) + gapLen);

            for (int b = 0; b < 5; ++b) {
                for (size_t i = 0; i < gapLen; ++i) {
                    buf.push_back(static_cast<float>(floorAmp * gauss(rng)));
                }
                for (size_t i = 0; i < burstLen; ++i) {
                    const double t = static_cast<double>(i) / sr;
                    const double env = 0.2 * std::exp(-t / 0.010);
                    buf.push_back(static_cast<float>(env * gauss(rng) + floorAmp * gauss(rng)));
                }
            }
            for (size_t i = 0; i < gapLen; ++i) {
                buf.push_back(static_cast<float>(floorAmp * gauss(rng)));
            }

            auto readings = engine.push(buf.data(), buf.size());
            int falseValid = 0;
            for (const auto& r : readings) {
                if (r.valid && !r.holding) ++falseValid;
            }
            if (falseValid != 0) {
                ctx.fail(__FILE__, __LINE__,
                         std::string("Knocks produced ") + std::to_string(falseValid) +
                         " valid readings" + (locked ? " (locked)" : " (free)"));
            }
            ++ctx.checks;
        }

        // 9d. Continuous 146.83 Hz hum (amp 0.06) below a real D4 (293.6648 Hz) strike
        //     Feed 0.15 s of the hum alone first, then the D4 strike with the same hum
        //     continuing across it. Run free and locked to L7.
        KOOK_CHECK_NEAR(ctx, tuning.targetFrequency("L7", 440.0, -50.0), 293.6648, 0.5);
        for (bool locked : {false, true}) {
            kook::TunerEngine engine(sr, 4096, 1024);
            engine.setTuning(tuning);
            engine.setComputeSpectrum(false);
            if (locked) engine.setLockedPosition("L7");

            const size_t leadIn = static_cast<size_t>(0.15 * sr);
            std::vector<float> humOnly(leadIn, 0.0f);
            for (size_t i = 0; i < leadIn; ++i) {
                const double t = static_cast<double>(i) / sr;
                humOnly[i] = static_cast<float>(0.06 * std::sin(2.0 * kPi * 146.83 * t));
            }
            engine.push(humOnly.data(), humOnly.size());

            auto strike = synthesizeSanturStrike(293.6648, sr, 1.0, 1.2, {0.0, 0.0, 0.0, 0.0}, -40.0, 1004);
            for (size_t i = 0; i < strike.size(); ++i) {
                const double t = static_cast<double>(leadIn + i) / sr;
                strike[i] = static_cast<float>(strike[i] + 0.06 * std::sin(2.0 * kPi * 146.83 * t));
            }

            auto readings = engine.push(strike.data(), strike.size());
            int validCount = 0;
            int outOfRange = 0;
            double maxErr = 0.0;
            for (const auto& r : readings) {
                if (r.valid && !r.holding) {
                    ++validCount;
                    const double err = std::fabs(centsError(r.freq, 293.6648));
                    if (err > maxErr) maxErr = err;
                    if (err > 30.0) ++outOfRange;
                }
            }
            KOOK_CHECK(ctx, validCount >= 8);
            if (outOfRange != 0) {
                ctx.fail(__FILE__, __LINE__,
                         std::string("Hum below D4 pulled ") + std::to_string(outOfRange) +
                         " readings >30c off (max=" + std::to_string(maxErr) + "c)" +
                         (locked ? " (locked)" : " (free)"));
            }
            ++ctx.checks;
        }
    }

    // 10. A koron rapid vanishing-fundamental sustain tests (shur-g)
    //     Models Bridge 4 sitting on a lossy soundpost/box resonance:
    //     - h=1 decays rapidly (tau = 0.12 s -> inside -40 dB noise floor after ~0.45 s)
    //     - h=3..6 decay moderately fast (tau = 0.22 s -> missing-fundamental beat vanishes too)
    //     - h=2 sustains strongly (tau = 1.8 s, amp = 0.9)
    {
        auto shurG = kook::theory::findPreset("shur-g");
        KOOK_CHECK(ctx, shurG != nullptr);
        const auto tuning = shurG->buildTuning();

        auto synthesizeVanishingF0Strike = [&](double f0, double durationSec, uint32_t seed) {
            const size_t n = static_cast<size_t>(durationSec * sr);
            std::vector<float> buf(n, 0.0f);
            std::mt19937 rng(seed);
            std::normal_distribution<double> gauss(0.0, 1.0);
            const double noiseAmp = std::pow(10.0, -40.0 / 20.0);
            const double B = 1e-4;
            const size_t attackSamples = static_cast<size_t>(0.030 * sr);

            for (size_t i = 0; i < n; ++i) {
                const double t = static_cast<double>(i) / sr;
                const double attackFade = (i < static_cast<size_t>(0.002 * sr))
                                              ? static_cast<double>(i) / (0.002 * sr)
                                              : 1.0;
                double s = 0.0;
                for (int h = 1; h <= 6; ++h) {
                    const double fh = f0 * h * std::sqrt(1.0 + B * h * h);
                    if (fh >= sr * 0.45) break;
                    double amp = 0.0;
                    if (h == 1) {
                        amp = 1.0 * std::exp(-t / 0.12);
                    } else if (h == 2) {
                        amp = 0.9 * std::exp(-t / 1.8);
                    } else {
                        amp = (0.5 / static_cast<double>(h - 1)) * std::exp(-t / 0.22);
                    }
                    s += amp * std::sin(2.0 * kPi * fh * t);
                }
                s *= 0.22 * attackFade;
                if (i < attackSamples) {
                    const double aEnv = 1.0 - static_cast<double>(i) / static_cast<double>(attackSamples);
                    s += 0.15 * aEnv * gauss(rng);
                }
                s += noiseAmp * gauss(rng);
                buf[i] = static_cast<float>(s);
            }
            return buf;
        };

        // 10a. L4 (213.7372 Hz) and M4 (427.4744 Hz), free and locked (4 cases)
        for (const auto& tc : std::vector<std::pair<std::string, double>>{{"L4", 213.7372}, {"M4", 427.4744}}) {
            for (bool locked : {false, true}) {
                kook::TunerEngine engine(sr, 4096, 1024);
                engine.setTuning(tuning);
                engine.setComputeSpectrum(false);
                if (locked) engine.setLockedPosition(tc.first);

                std::vector<float> stream(static_cast<size_t>(0.15 * sr), 0.0f);
                auto strike = synthesizeVanishingF0Strike(tc.second, 1.3, locked ? 1101 : 1102);
                stream.insert(stream.end(), strike.begin(), strike.end());

                auto readings = engine.push(stream.data(), stream.size());
                int validCount = 0;
                double maxErr = 0.0;
                for (const auto& r : readings) {
                    if (r.valid && !r.holding) {
                        ++validCount;
                        const double err = std::fabs(centsError(r.freq, tc.second));
                        if (err > maxErr) maxErr = err;
                    }
                }
                KOOK_CHECK(ctx, validCount >= 25);
                if (maxErr > 3.0) {
                    ctx.fail(__FILE__, __LINE__,
                             "Vanishing-f0 A koron jumped on " + tc.first +
                             (locked ? " (locked)" : " (free)") +
                             ": max error = " + std::to_string(maxErr) + " cents");
                }
                ++ctx.checks;
            }
        }

        // 10b. Real octave step-up in Free mode: 0.6 s L4 (vanishing f0) -> 0.05 s tail -> 0.7 s M4
        {
            kook::TunerEngine engine(sr, 4096, 1024);
            engine.setTuning(tuning);
            engine.setComputeSpectrum(false);

            std::vector<float> leadIn(static_cast<size_t>(0.15 * sr), 0.0f);
            auto l4Strike = synthesizeVanishingF0Strike(213.7372, 0.6, 1110);
            engine.push(leadIn.data(), leadIn.size());
            engine.push(l4Strike.data(), l4Strike.size());

            std::vector<float> tail(static_cast<size_t>(0.05 * sr), 0.0f);
            engine.push(tail.data(), tail.size());

            auto m4Strike = synthesizeSanturStrike(427.4744, sr, 0.7, 1.2, {0.0, 0.0, 0.0, 0.0}, -40.0, 1111);
            auto readings = engine.push(m4Strike.data(), m4Strike.size());

            int m4Valid = 0;
            for (const auto& r : readings) {
                if (r.valid && !r.holding && std::fabs(centsError(r.freq, 427.4744)) <= 3.0) {
                    ++m4Valid;
                }
            }
            if (m4Valid < 8) {
                ctx.fail(__FILE__, __LINE__,
                         "Octave step-up L4->M4 only produced " + std::to_string(m4Valid) +
                         " valid M4 readings (expected >= 8)");
            }
            ++ctx.checks;
        }
    }

    std::cout << "test_dsp: " << ctx.checks << " checks, "
              << ctx.failures << " failures\n";
    return ctx.failures == 0 ? 0 : 1;
}
