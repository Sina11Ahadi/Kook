#pragma once

#include "kook/theory/note.hpp"

#include <string>
#include <vector>

namespace kook::theory {

enum class Register : int {
    Low    = 0,  // Brass / yellow courses, right bridges
    Middle = 1,  // Steel / white courses, right side of left bridges
    High   = 2   // Same steel courses, left side of left bridges (always Middle + 1 octave)
};

// Bitmask for register targeting in gusheh overrides.
enum RegisterMask : unsigned int {
    RegNone = 0,
    RegLow  = 1u << 0,
    RegMid  = 1u << 1, // Also governs High automatically
    RegBoth = RegLow | RegMid
};

struct SanturPosition {
    std::string id;   // "L1".."L9", "M1".."M9", "H1".."H9"
    Register reg = Register::Low;
    int course = 1;   // 1..numBridges (1 = lowest, closest to player)
    Letter letter = Letter::E;
    int octave = 3;

    // For High register, returns the matching Middle position id (e.g. "H4" -> "M4").
    std::string masterId() const {
        if (reg == Register::High) {
            return "M" + std::to_string(course);
        }
        return id;
    }
};

class SanturLayout {
public:
    explicit SanturLayout(int bridges = 9,
                          Letter baseLetter = Letter::E,
                          int lowBaseOctave = 3);

    int numBridges() const { return numBridges_; }
    const std::vector<SanturPosition>& positions() const { return positions_; }
    const SanturPosition* findPosition(const std::string& id) const;

    static SanturLayout standard9Bridge();
    static SanturLayout tenBridge();
    static SanturLayout elevenBridge();
    static SanturLayout twelveBridge();

private:
    int numBridges_ = 9;
    std::vector<SanturPosition> positions_;
};

} // namespace kook::theory
