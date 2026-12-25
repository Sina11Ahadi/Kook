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

    std::cout << "test_dsp: " << ctx.checks << " checks, "
              << ctx.failures << " failures\n";
    return ctx.failures == 0 ? 0 : 1;
}
