#include "kook/theory/note_names.hpp"
#include "kook/theory/presets.hpp"
#include "kook/tuner_engine.hpp"

#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

struct WavData {
    uint32_t sampleRate = 0;
    std::vector<float> mono;
};

uint16_t readU16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8));
}

uint32_t readU32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

bool loadWav(const std::string& path, WavData& out, std::string& err) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        err = "Failed to open file: " + path;
        return false;
    }

    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),
                               std::istreambuf_iterator<char>());
    if (bytes.size() < 44) {
        err = "File too small to be a valid WAV";
        return false;
    }
    if (std::memcmp(bytes.data(), "RIFF", 4) != 0 ||
        std::memcmp(bytes.data() + 8, "WAVE", 4) != 0) {
        err = "Not a RIFF/WAVE file";
        return false;
    }

    uint16_t audioFormat = 0;
    uint16_t numChannels = 0;
    uint32_t sampleRate = 0;
    uint16_t bitsPerSample = 0;
    size_t dataOffset = 0;
    uint32_t dataSize = 0;

    size_t pos = 12;
    while (pos + 8 <= bytes.size()) {
        const uint8_t* chunk = bytes.data() + pos;
        uint32_t size = readU32(chunk + 4);
        if (std::memcmp(chunk, "fmt ", 4) == 0 && size >= 16 && pos + 8 + size <= bytes.size()) {
            audioFormat = readU16(chunk + 8);
            numChannels = readU16(chunk + 10);
            sampleRate = readU32(chunk + 12);
            bitsPerSample = readU16(chunk + 22);
        } else if (std::memcmp(chunk, "data", 4) == 0) {
            dataOffset = pos + 8;
            dataSize = std::min<uint32_t>(size, static_cast<uint32_t>(bytes.size() - dataOffset));
        }
        pos += 8 + size + (size & 1u);
    }

    if (numChannels == 0 || sampleRate == 0 || dataOffset == 0 || dataSize == 0) {
        err = "Missing fmt or data chunk";
        return false;
    }

    if (audioFormat == 1 && bitsPerSample == 16) {
        const size_t frameBytes = static_cast<size_t>(numChannels) * 2;
        const size_t frames = dataSize / frameBytes;
        out.mono.resize(frames, 0.0f);
        for (size_t i = 0; i < frames; ++i) {
            double sum = 0.0;
            for (uint16_t ch = 0; ch < numChannels; ++ch) {
                const uint8_t* s = bytes.data() + dataOffset + i * frameBytes + ch * 2;
                int16_t val = static_cast<int16_t>(readU16(s));
                sum += static_cast<double>(val) / 32768.0;
            }
            out.mono[i] = static_cast<float>(sum / numChannels);
        }
    } else if (audioFormat == 3 && bitsPerSample == 32) {
        const size_t frameBytes = static_cast<size_t>(numChannels) * 4;
        const size_t frames = dataSize / frameBytes;
        out.mono.resize(frames, 0.0f);
        for (size_t i = 0; i < frames; ++i) {
            double sum = 0.0;
            for (uint16_t ch = 0; ch < numChannels; ++ch) {
                float val = 0.0f;
                std::memcpy(&val, bytes.data() + dataOffset + i * frameBytes + ch * 4, 4);
                sum += static_cast<double>(val);
            }
            out.mono[i] = static_cast<float>(sum / numChannels);
        }
    } else {
        err = "Unsupported WAV format (only PCM16 and IEEE Float32 supported)";
        return false;
    }

    out.sampleRate = sampleRate;
    return true;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: kook_analyze <file.wav> [--preset shur-g] [--a4 440] [--koron -50]\n";
        return 1;
    }

    std::string wavPath = argv[1];
    std::string presetId = "shur-g";
    double a4 = 440.0;
    double koronCents = -50.0;

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--preset" && i + 1 < argc) {
            presetId = argv[++i];
        } else if (arg == "--a4" && i + 1 < argc) {
            a4 = std::stod(argv[++i]);
        } else if (arg == "--koron" && i + 1 < argc) {
            koronCents = std::stod(argv[++i]);
        }
    }

    const auto* preset = kook::theory::findPreset(presetId);
    if (!preset) {
        std::cerr << "Unknown preset: " << presetId << "\n";
        return 1;
    }

    WavData wav;
    std::string err;
    if (!loadWav(wavPath, wav, err)) {
        std::cerr << "Error: " << err << "\n";
        return 1;
    }

    auto tuning = preset->buildTuning();
    kook::TunerEngine engine(wav.sampleRate, 4096, 1024);
    engine.setTuning(tuning);
    engine.setA4(a4);
    engine.setKoronCents(koronCents);
    engine.setComputeSpectrum(false);

    std::cout << "Analyzing " << wavPath << " (" << wav.sampleRate << " Hz, "
              << (static_cast<double>(wav.mono.size()) / wav.sampleRate) << " s) with preset "
              << preset->nameEn << "\n";
    std::cout << "time_s\tfreq_hz\tpos\tnote\tcents\tbeat_hz\n";

    auto readings = engine.push(wav.mono.data(), wav.mono.size());
    std::cout << std::fixed << std::setprecision(2);
    for (size_t i = 0; i < readings.size(); ++i) {
        const auto& r = readings[i];
        if (!r.valid || r.holding) continue;
        double t = static_cast<double>(i * engine.hopSize() + engine.windowSize()) / wav.sampleRate;
        auto note = tuning.noteFor(r.matchedId);
        auto fmt = kook::theory::NoteNames::format(note,
                                                   kook::theory::Lang::En,
                                                   kook::theory::NoteScheme::Solfege,
                                                   true);
        std::cout << t << "\t"
                  << r.freq << "\t"
                  << r.matchedId << "\t"
                  << fmt.plainText() << "\t"
                  << (r.cents >= 0 ? "+" : "") << r.cents << "\t"
                  << r.beatHz << "\n";
    }
    return 0;
}
