#pragma once

#include "kook/theory/note.hpp"

#include <array>
#include <string>

namespace kook::theory {

struct Mode {
    std::string id;
    // 7 consecutive scale intervals in quarter tones; must sum to 24.
    std::array<int, 7> steps{};
};

// Returns the accidental (in quarter tones) for each Letter (indexed by static_cast<int>(Letter)).
// Walks 7 consecutive letters starting at tonic.letter.
std::array<int, 7> buildScaleAccidentals(Letter tonicLetter, int tonicAcc, const Mode& mode);

namespace Modes {
const Mode& shur();
const Mode& nava();
const Mode& homayoun();
const Mode& bayatEsfahan();
const Mode& segah();
const Mode& chahargah();
const Mode& mahur();
const Mode& rastPanjgah();
const Mode& major();
const Mode& naturalMinor();
const Mode& harmonicMinor();
} // namespace Modes

} // namespace kook::theory
