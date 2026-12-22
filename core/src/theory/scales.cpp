#include "kook/theory/scales.hpp"

#include <stdexcept>

namespace kook::theory {

std::array<int, 7> buildScaleAccidentals(Letter tonicLetter, int tonicAcc, const Mode& mode) {
    int sum = 0;
    for (int s : mode.steps) sum += s;
    if (sum != 24) {
        throw std::invalid_argument("Mode steps must sum to 24 quarter tones: " + mode.id);
    }

    std::array<int, 7> result{};
    const int tonicNatQT = naturalQuarterTone(tonicLetter);
    int actualOffsetFromTonic = 0;

    for (int i = 0; i < 7; ++i) {
        Letter cur = nextLetter(tonicLetter, i);
        int natDist = naturalQuarterTone(cur) - tonicNatQT;
        if (natDist < 0) natDist += 24;
        if (i > 0 && natDist == 0) natDist = 24;

        // actualQT relative to tonic natural: tonicAcc + actualOffsetFromTonic
        int acc = (tonicAcc + actualOffsetFromTonic) - natDist;
        result[static_cast<int>(cur)] = acc;
        actualOffsetFromTonic += mode.steps[static_cast<size_t>(i)];
    }

    return result;
}

namespace Modes {

const Mode& shur() {
    static const Mode m{"shur", {3, 3, 4, 4, 2, 4, 4}};
    return m;
}

const Mode& nava() {
    static const Mode m{"nava", {4, 2, 4, 4, 3, 3, 4}};
    return m;
}

const Mode& homayoun() {
    static const Mode m{"homayoun", {3, 5, 2, 4, 2, 4, 4}};
    return m;
}

const Mode& bayatEsfahan() {
    static const Mode m{"bayat_esfahan", {4, 2, 4, 4, 3, 5, 2}};
    return m;
}

const Mode& segah() {
    static const Mode m{"segah", {4, 3, 4, 3, 3, 4, 3}};
    return m;
}

const Mode& chahargah() {
    static const Mode m{"chahargah", {3, 5, 2, 4, 3, 5, 2}};
    return m;
}

const Mode& mahur() {
    static const Mode m{"mahur", {4, 4, 2, 4, 4, 4, 2}};
    return m;
}

const Mode& rastPanjgah() {
    static const Mode m{"rast_panjgah", {4, 4, 2, 4, 4, 4, 2}};
    return m;
}

const Mode& major() {
    static const Mode m{"major", {4, 4, 2, 4, 4, 4, 2}};
    return m;
}

const Mode& naturalMinor() {
    static const Mode m{"natural_minor", {4, 2, 4, 4, 2, 4, 4}};
    return m;
}

const Mode& harmonicMinor() {
    static const Mode m{"harmonic_minor", {4, 2, 4, 4, 2, 6, 2}};
    return m;
}

} // namespace Modes

} // namespace kook::theory
