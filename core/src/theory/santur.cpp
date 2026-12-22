#include "kook/theory/santur.hpp"

namespace kook::theory {

SanturLayout::SanturLayout(int bridges, Letter baseLetter, int lowBaseOctave)
    : numBridges_(bridges) {
    positions_.reserve(static_cast<size_t>(bridges * 3));

    auto addRow = [&](Register reg, const char* prefix, int startOctave) {
        Letter l = baseLetter;
        int oct = startOctave;
        for (int i = 1; i <= bridges; ++i) {
            SanturPosition p;
            p.id = std::string(prefix) + std::to_string(i);
            p.reg = reg;
            p.course = i;
            p.letter = l;
            p.octave = oct;
            positions_.push_back(std::move(p));

            if (l == Letter::B) {
                ++oct;
            }
            l = nextLetter(l, 1);
        }
    };

    addRow(Register::Low,    "L", lowBaseOctave);
    addRow(Register::Middle, "M", lowBaseOctave + 1);
    addRow(Register::High,   "H", lowBaseOctave + 2);
}

const SanturPosition* SanturLayout::findPosition(const std::string& id) const {
    for (const auto& p : positions_) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

SanturLayout SanturLayout::standard9Bridge() {
    return SanturLayout(9, Letter::E, 3);
}

SanturLayout SanturLayout::tenBridge() {
    return SanturLayout(10, Letter::E, 3);
}

SanturLayout SanturLayout::elevenBridge() {
    return SanturLayout(11, Letter::E, 3);
}

SanturLayout SanturLayout::twelveBridge() {
    return SanturLayout(12, Letter::E, 3);
}

} // namespace kook::theory
