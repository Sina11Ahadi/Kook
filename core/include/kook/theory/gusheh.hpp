#pragma once

#include "kook/theory/presets.hpp"
#include "kook/theory/santur.hpp"
#include "kook/theory/tuning.hpp"

#include <string>
#include <vector>

namespace kook::theory {

struct GushehOverride {
    int degree = 1;       // 1..7 relative to parent preset tonic
    int accShift = 0;     // quarter-tone shift relative to parent scale
    RegisterMask regs = RegBoth;
};

struct Gusheh {
    std::string id;
    std::string nameEn;
    std::string nameFa;
    std::string parentGroupId; // matches Preset::groupId, e.g. "shur", "mahur", "segah", etc.
    std::vector<GushehOverride> overrides;
    int shahedDegree = 0; // 1..7, or 0 if unspecified
    int istDegree = 0;    // 1..7, or 0 if unspecified
    bool verified = false;
    std::string sourceNote;
    std::string descriptionEn;
    std::string descriptionFa;

    Tuning applyTo(const Preset& parentPreset,
                   const SanturLayout& layout = SanturLayout::standard9Bridge()) const;
};

const std::vector<Gusheh>& allGushehs();
std::vector<Gusheh> gushehsForGroup(const std::string& parentGroupId);
const Gusheh* findGusheh(const std::string& id);

} // namespace kook::theory
