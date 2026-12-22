#pragma once

#include "kook/theory/note.hpp"
#include "kook/theory/santur.hpp"
#include "kook/theory/scales.hpp"
#include "kook/theory/tuning.hpp"

#include <string>
#include <vector>

namespace kook::theory {

enum class PresetFamily : int {
    Dastgah = 0,
    Avaz    = 1,
    Western = 2
};

struct ScaleRoleInfo {
    int istDegree = 1;                  // 1..7 (0 if unspecified)
    int shahedDegree = 1;               // 1..7 (0 if unspecified)
    std::vector<int> moteghayerDegrees; // 1..7
    std::string noteEn;
    std::string noteFa;
};

struct PresetOverride {
    int degree = 1;       // 1..7 relative to tonic
    int accShift = 0;     // quarter-tone shift relative to base mode
    RegisterMask regs = RegBoth;
};

struct Preset {
    std::string id;
    std::string groupId;   // e.g. "shur", "mahur", "major", "natural_minor", "harmonic_minor"
    std::string nameEn;
    std::string nameFa;
    PresetFamily family = PresetFamily::Dastgah;
    Letter tonicLetter = Letter::C;
    int tonicAcc = Acc::Natural;
    Mode mode;
    std::string parentDastgahId; // For avazes, e.g. "shur"
    ScaleRoleInfo roles;
    std::vector<PresetOverride> overrides;

    Tuning buildTuning(const SanturLayout& layout = SanturLayout::standard9Bridge()) const;
    Note tonicNote(int octave = 4) const { return Note{tonicLetter, tonicAcc, octave}; }
    std::vector<Letter> lettersWithDegree(int degree) const;
};

const std::vector<Preset>& allPresets();
const Preset* findPreset(const std::string& id);
std::vector<Preset> presetsByFamily(PresetFamily family);

} // namespace kook::theory
