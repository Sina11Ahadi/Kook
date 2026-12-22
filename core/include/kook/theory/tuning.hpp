#pragma once

#include "kook/theory/note.hpp"
#include "kook/theory/santur.hpp"

#include <array>
#include <string>
#include <unordered_map>
#include <vector>

namespace kook::theory {

struct TuningDiffEntry {
    std::string positionId;
    Register reg = Register::Low;
    int course = 1;
    Letter letter = Letter::E;
    int octave = 3;
    int fromAcc = Acc::Natural;
    int toAcc = Acc::Natural;
    int deltaQuarterTones() const { return toAcc - fromAcc; }
};

class Tuning {
public:
    explicit Tuning(SanturLayout layout = SanturLayout::standard9Bridge());

    const SanturLayout& layout() const { return layout_; }

    // Set accidental on a Low or Middle course. Passing a High id updates its Middle master.
    void setCourseAccidental(const std::string& id, int acc);
    void setCourseAccidental(Register reg, int course, int acc);
    void setLetterAccidental(Letter letter, int acc, RegisterMask regs = RegBoth);
    void applyScaleAccidentals(const std::array<int, 7>& letterAccs, RegisterMask regs = RegBoth);

    // Optional per-course fine cent offset (for custom temperaments/tunings).
    void setCourseCentOffset(const std::string& id, double cents);
    double courseCentOffset(const std::string& id) const;

    // Gets accidental for any position (High always returns its Middle course accidental).
    int accidentalFor(const std::string& id) const;
    Note noteFor(const std::string& id) const;
    double targetFrequency(const std::string& id,
                           double a4 = 440.0,
                           double koronCents = -50.0) const;

    // Computes differences between `from` and `to` over tunable courses (L1..Ln, M1..Mn).
    // High courses are derived from Middle and omitted to avoid redundant retuning instructions.
    static std::vector<TuningDiffEntry> diff(const Tuning& from, const Tuning& to);

    // Builds a Tuning from a single letter->accidental map across both rows.
    static Tuning fromScale(const std::array<int, 7>& letterAccs,
                            const SanturLayout& layout = SanturLayout::standard9Bridge());

private:
    SanturLayout layout_;
    std::unordered_map<std::string, int> accs_;       // keyed by L* and M*
    std::unordered_map<std::string, double> offsets_; // keyed by L* and M*
};

} // namespace kook::theory
