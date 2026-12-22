#include "kook/theory/note_names.hpp"

namespace kook::theory {

std::string FormattedNote::plainText() const {
    std::string out = base;
    if (!accidentalText.empty()) {
        out += accidentalText;
    }
    if (showOctave) {
        out += std::to_string(octave);
    }
    return out;
}

std::string NoteNames::letterName(Letter letter, Lang lang, NoteScheme scheme) {
    const int idx = static_cast<int>(letter) % 7;
    if (scheme == NoteScheme::Letter) {
        static const char* kEnLetters[7] = {"C", "D", "E", "F", "G", "A", "B"};
        // For Persian UI + Letter scheme, Latin letters are standardly used
        return kEnLetters[idx];
    }
    if (lang == Lang::Fa) {
        static const char* kFaSolfege[7] = {"دو", "ر", "می", "فا", "سل", "لا", "سی"};
        return kFaSolfege[idx];
    }
    static const char* kEnSolfege[7] = {"Do", "Re", "Mi", "Fa", "Sol", "La", "Si"};
    return kEnSolfege[idx];
}

std::string NoteNames::accidentalKey(int acc) {
    switch (acc) {
        case Acc::DoubleFlat:  return "double_flat";
        case Acc::Flat:        return "flat";
        case Acc::Koron:       return "koron";
        case Acc::Natural:     return "natural";
        case Acc::Sori:        return "sori";
        case Acc::Sharp:       return "sharp";
        case Acc::DoubleSharp: return "double_sharp";
        default:               return acc < 0 ? "flat" : "sharp";
    }
}

std::string NoteNames::accidentalSymbol(int acc) {
    // Plain-text fallback symbols (UI renders SVGs for crisp koron/sori glyphs)
    switch (acc) {
        case Acc::DoubleFlat:  return "bb";
        case Acc::Flat:        return "♭";
        case Acc::Koron:       return "𝅰"; // fallback; UI uses SVG
        case Acc::Natural:     return "";
        case Acc::Sori:        return "𝅱"; // fallback; UI uses SVG
        case Acc::Sharp:       return "♯";
        case Acc::DoubleSharp: return "x";
        default:               return "";
    }
}

std::string NoteNames::accidentalWord(int acc, Lang lang) {
    if (lang == Lang::Fa) {
        switch (acc) {
            case Acc::DoubleFlat:  return "دوبل‌بمل";
            case Acc::Flat:        return "بمل";
            case Acc::Koron:       return "کرن";
            case Acc::Natural:     return "بکار";
            case Acc::Sori:        return "سری";
            case Acc::Sharp:       return "دیز";
            case Acc::DoubleSharp: return "دوبل‌دیز";
            default:               return "";
        }
    }
    switch (acc) {
        case Acc::DoubleFlat:  return "double flat";
        case Acc::Flat:        return "flat";
        case Acc::Koron:       return "koron";
        case Acc::Natural:     return "natural";
        case Acc::Sori:        return "sori";
        case Acc::Sharp:       return "sharp";
        case Acc::DoubleSharp: return "double sharp";
        default:               return "";
    }
}

FormattedNote NoteNames::format(const Note& note,
                                Lang lang,
                                NoteScheme scheme,
                                bool withOctave,
                                bool showNatural) {
    FormattedNote f;
    f.base = letterName(note.letter, lang, scheme);
    f.accidentalKey = accidentalKey(note.acc);
    if (note.acc == Acc::Natural && !showNatural) {
        f.accidentalText = "";
    } else if (note.acc == Acc::Natural && showNatural) {
        f.accidentalText = (lang == Lang::Fa) ? " بکار" : "♮";
    } else if (lang == Lang::Fa) {
        f.accidentalText = " " + accidentalWord(note.acc, Lang::Fa);
    } else {
        // Compact ASCII/Unicode friendly text for CLI / logs
        switch (note.acc) {
            case Acc::DoubleFlat:  f.accidentalText = "bb"; break;
            case Acc::Flat:        f.accidentalText = "b";  break;
            case Acc::Koron:       f.accidentalText = "k";  break;
            case Acc::Sori:        f.accidentalText = "s";  break;
            case Acc::Sharp:       f.accidentalText = "#";  break;
            case Acc::DoubleSharp: f.accidentalText = "##"; break;
            default:               f.accidentalText = "";   break;
        }
    }
    f.octave = note.octave;
    f.showOctave = withOctave;
    return f;
}

std::string NoteNames::positionLabel(const std::string& posId, Lang lang) {
    if (posId.empty()) return "";
    if (lang == Lang::Fa) {
        char reg = posId[0];
        std::string num = posId.substr(1);
        if (reg == 'L') return "زرد " + num;
        if (reg == 'M') return "سفید " + num;
        if (reg == 'H') return "پشت خرک " + num;
    }
    return posId;
}

} // namespace kook::theory
