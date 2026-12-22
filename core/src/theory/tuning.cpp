#include "kook/theory/tuning.hpp"

#include <stdexcept>

namespace kook::theory {

Tuning::Tuning(SanturLayout layout)
    : layout_(std::move(layout)) {
    for (const auto& p : layout_.positions()) {
        if (p.reg != Register::High) {
            accs_[p.id] = Acc::Natural;
            offsets_[p.id] = 0.0;
        }
    }
}

void Tuning::setCourseAccidental(const std::string& id, int acc) {
    const SanturPosition* pos = layout_.findPosition(id);
    if (!pos) return;
    accs_[pos->masterId()] = acc;
}

void Tuning::setCourseAccidental(Register reg, int course, int acc) {
    if (reg == Register::High) {
        reg = Register::Middle;
    }
    const std::string prefix = (reg == Register::Low) ? "L" : "M";
    setCourseAccidental(prefix + std::to_string(course), acc);
}

void Tuning::setLetterAccidental(Letter letter, int acc, RegisterMask regs) {
    for (const auto& p : layout_.positions()) {
        if (p.letter != letter) continue;
        if (p.reg == Register::Low && (regs & RegLow)) {
            accs_[p.id] = acc;
        } else if (p.reg == Register::Middle && (regs & RegMid)) {
            accs_[p.id] = acc;
        }
    }
}

void Tuning::applyScaleAccidentals(const std::array<int, 7>& letterAccs, RegisterMask regs) {
    for (const auto& p : layout_.positions()) {
        const int acc = letterAccs[static_cast<int>(p.letter)];
        if (p.reg == Register::Low && (regs & RegLow)) {
            accs_[p.id] = acc;
        } else if (p.reg == Register::Middle && (regs & RegMid)) {
            accs_[p.id] = acc;
        }
    }
}

void Tuning::setCourseCentOffset(const std::string& id, double cents) {
    const SanturPosition* pos = layout_.findPosition(id);
    if (!pos) return;
    offsets_[pos->masterId()] = cents;
}

double Tuning::courseCentOffset(const std::string& id) const {
    const SanturPosition* pos = layout_.findPosition(id);
    if (!pos) return 0.0;
    auto it = offsets_.find(pos->masterId());
    return (it != offsets_.end()) ? it->second : 0.0;
}

int Tuning::accidentalFor(const std::string& id) const {
    const SanturPosition* pos = layout_.findPosition(id);
    if (!pos) return Acc::Natural;
    auto it = accs_.find(pos->masterId());
    return (it != accs_.end()) ? it->second : Acc::Natural;
}

Note Tuning::noteFor(const std::string& id) const {
    const SanturPosition* pos = layout_.findPosition(id);
    if (!pos) return Note{};
    return Note{pos->letter, accidentalFor(id), pos->octave};
}

double Tuning::targetFrequency(const std::string& id, double a4, double koronCents) const {
    const Note n = noteFor(id);
    const double baseCents = n.centsFromA4(koronCents) + courseCentOffset(id);
    return a4 * std::pow(2.0, baseCents / 1200.0);
}

std::vector<TuningDiffEntry> Tuning::diff(const Tuning& from, const Tuning& to) {
    std::vector<TuningDiffEntry> changes;
    for (const auto& p : to.layout().positions()) {
        if (p.reg == Register::High) continue; // High follows Middle
        int a = from.accidentalFor(p.id);
        int b = to.accidentalFor(p.id);
        if (a != b) {
            TuningDiffEntry e;
            e.positionId = p.id;
            e.reg = p.reg;
            e.course = p.course;
            e.letter = p.letter;
            e.octave = p.octave;
            e.fromAcc = a;
            e.toAcc = b;
            changes.push_back(std::move(e));
        }
    }
    return changes;
}

Tuning Tuning::fromScale(const std::array<int, 7>& letterAccs, const SanturLayout& layout) {
    Tuning t(layout);
    t.applyScaleAccidentals(letterAccs, RegBoth);
    return t;
}

} // namespace kook::theory
