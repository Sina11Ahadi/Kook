#pragma once

#include <cmath>
#include <string>

namespace kook::theory {

enum class Letter : int {
    C = 0,
    D = 1,
    E = 2,
    F = 3,
    G = 4,
    A = 5,
    B = 6
};

// Accidental encoded as quarter-tone offset:
//   double-flat = -4, flat = -2, koron = -1, natural = 0,
//   sori = +1, sharp = +2, double-sharp = +4.
namespace Acc {
constexpr int DoubleFlat  = -4;
constexpr int Flat        = -2;
constexpr int Koron       = -1;
constexpr int Natural     =  0;
constexpr int Sori        =  1;
constexpr int Sharp       =  2;
constexpr int DoubleSharp =  4;
} // namespace Acc

inline int naturalSemitone(Letter l) {
    static constexpr int kSemis[7] = {0, 2, 4, 5, 7, 9, 11};
    return kSemis[static_cast<int>(l) % 7];
}

inline int naturalQuarterTone(Letter l) {
    return naturalSemitone(l) * 2;
}

inline Letter nextLetter(Letter l, int steps = 1) {
    int v = (static_cast<int>(l) + steps) % 7;
    if (v < 0) v += 7;
    return static_cast<Letter>(v);
}

inline double accidentalCents(int acc, double koronCents = -50.0) {
    // koronCents is negative by convention (e.g. -50.0 in 24-EDO, -35.0 in Farhat-style).
    const double absKoron = std::abs(koronCents);
    const int semisPart = acc / 2;   // truncates toward zero
    const int qtPart    = acc % 2;   // -1, 0, or +1
    return semisPart * 100.0 + qtPart * absKoron;
}

struct Note {
    Letter letter = Letter::C;
    int acc = Acc::Natural;
    int octave = 4;

    bool operator==(const Note& other) const {
        return letter == other.letter && acc == other.acc && octave == other.octave;
    }
    bool operator!=(const Note& other) const { return !(*this == other); }

    double centsFromA4(double koronCents = -50.0) const {
        const int midiNatural = octave * 12 + naturalSemitone(letter);
        // A4 in this scheme is 4*12 + 9 = 57.
        const int semiOffset = midiNatural - 57;
        return semiOffset * 100.0 + accidentalCents(acc, koronCents);
    }

    double freq(double a4 = 440.0, double koronCents = -50.0) const {
        return a4 * std::pow(2.0, centsFromA4(koronCents) / 1200.0);
    }

    // Total pitch in quarter-tones from C0 (assuming strict 24-EDO).
    int quarterToneIndex() const {
        return octave * 24 + naturalQuarterTone(letter) + acc;
    }
};

} // namespace kook::theory
