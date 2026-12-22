#pragma once

#include "kook/theory/note.hpp"

#include <string>

namespace kook::theory {

enum class Lang : int {
    En = 0,
    Fa = 1
};

enum class NoteScheme : int {
    Letter  = 0,  // C D E F G A B
    Solfege = 1   // Do Re Mi Fa Sol La Si
};

struct FormattedNote {
    std::string base;           // e.g. "A", "Sol", "لا", "سل"
    std::string accidentalKey;  // "double_flat", "flat", "koron", "natural", "sori", "sharp", "double_sharp"
    std::string accidentalText; // localized text or symbol
    int octave = 4;
    bool showOctave = false;

    std::string plainText() const;
};

class NoteNames {
public:
    static std::string letterName(Letter letter, Lang lang, NoteScheme scheme);
    static std::string accidentalKey(int acc);
    static std::string accidentalSymbol(int acc);
    static std::string accidentalWord(int acc, Lang lang);
    static FormattedNote format(const Note& note,
                                Lang lang,
                                NoteScheme scheme,
                                bool withOctave = false,
                                bool showNatural = false);
    static std::string positionLabel(const std::string& posId, Lang lang);
};

} // namespace kook::theory
