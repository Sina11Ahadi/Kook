#include "check.hpp"

#include "kook/theory/gusheh.hpp"
#include "kook/theory/note.hpp"
#include "kook/theory/note_names.hpp"
#include "kook/theory/presets.hpp"
#include "kook/theory/santur.hpp"
#include "kook/theory/scales.hpp"
#include "kook/theory/tuning.hpp"

#include <array>
#include <iostream>
#include <set>
#include <string>

using namespace kook::theory;

static void checkRowAccidentals(kook::test::Context& ctx,
                                const Tuning& t,
                                const char* label,
                                const std::array<int, 9>& expected) {
    for (int i = 1; i <= 9; ++i) {
        std::string lid = "L" + std::to_string(i);
        std::string mid = "M" + std::to_string(i);
        std::string hid = "H" + std::to_string(i);
        int exp = expected[static_cast<size_t>(i - 1)];
        ++ctx.checks;
        if (t.accidentalFor(lid) != exp) {
            ctx.fail(__FILE__, __LINE__, std::string(label) + " " + lid +
                     " expected " + std::to_string(exp) +
                     " got " + std::to_string(t.accidentalFor(lid)));
        }
        ++ctx.checks;
        if (t.accidentalFor(mid) != exp) {
            ctx.fail(__FILE__, __LINE__, std::string(label) + " " + mid +
                     " expected " + std::to_string(exp) +
                     " got " + std::to_string(t.accidentalFor(mid)));
        }
        ++ctx.checks;
        if (t.accidentalFor(hid) != exp) {
            ctx.fail(__FILE__, __LINE__, std::string(label) + " " + hid +
                     " expected " + std::to_string(exp) +
                     " got " + std::to_string(t.accidentalFor(hid)));
        }
    }
}

int main() {
    kook::test::Context ctx;

    // 1. Standard 9-bridge layout
    auto layout = SanturLayout::standard9Bridge();
    KOOK_CHECK_EQ(ctx, layout.numBridges(), 9);
    KOOK_CHECK_EQ(ctx, layout.positions().size(), 27u);
    KOOK_CHECK(ctx, layout.findPosition("L1") != nullptr);
    KOOK_CHECK_EQ(ctx, layout.findPosition("L1")->octave, 3);
    KOOK_CHECK_EQ(ctx, layout.findPosition("M1")->octave, 4);
    KOOK_CHECK_EQ(ctx, layout.findPosition("H9")->octave, 6);
    KOOK_CHECK_EQ(ctx, layout.findPosition("H4")->masterId(), std::string("M4"));

    // 2. Frequencies
    Note a4{Letter::A, Acc::Natural, 4};
    KOOK_CHECK_NEAR(ctx, a4.freq(440.0, -50.0), 440.0, 0.001);

    Note a4k{Letter::A, Acc::Koron, 4};
    KOOK_CHECK_NEAR(ctx, a4k.freq(440.0, -50.0), 440.0 * std::pow(2.0, -50.0 / 1200.0), 0.001);
    KOOK_CHECK_NEAR(ctx, a4k.freq(440.0, -50.0), 427.474, 0.01);

    Note a4k35{Letter::A, Acc::Koron, 4};
    KOOK_CHECK_NEAR(ctx, a4k35.freq(440.0, -35.0), 440.0 * std::pow(2.0, -35.0 / 1200.0), 0.001);

    Note e3{Letter::E, Acc::Natural, 3};
    KOOK_CHECK_NEAR(ctx, e3.freq(440.0, -50.0), 164.8138, 0.01);

    Note f6{Letter::F, Acc::Natural, 6};
    KOOK_CHECK_NEAR(ctx, f6.freq(440.0, -50.0), 1396.9129, 0.01);

    // 3. Preset row checks (courses 1..9 = E F G A B C D E F)
    const int F = Acc::Flat;
    const int K = Acc::Koron;
    const int N = Acc::Natural;
    const int S = Acc::Sharp;

    auto shurG = findPreset("shur-g");
    KOOK_CHECK(ctx, shurG != nullptr);
    if (shurG) {
        checkRowAccidentals(ctx, shurG->buildTuning(layout), "Shur G",
                            {F, N, N, K, F, N, N, F, N});
    }

    auto mahurC = findPreset("mahur-c");
    KOOK_CHECK(ctx, mahurC != nullptr);
    if (mahurC) {
        checkRowAccidentals(ctx, mahurC->buildTuning(layout), "Mahur C",
                            {N, N, N, N, N, N, N, N, N});
    }

    auto segahAk = findPreset("segah-ak");
    KOOK_CHECK(ctx, segahAk != nullptr);
    if (segahAk) {
        checkRowAccidentals(ctx, segahAk->buildTuning(layout), "Segah Ak",
                            {K, N, N, K, K, N, N, K, N});
    }

    auto chahargahC = findPreset("chahargah-c");
    KOOK_CHECK(ctx, chahargahC != nullptr);
    if (chahargahC) {
        checkRowAccidentals(ctx, chahargahC->buildTuning(layout), "Chahargah C",
                            {N, N, N, K, N, N, K, N, N});
    }

    auto homayounG = findPreset("homayoun-g");
    KOOK_CHECK(ctx, homayounG != nullptr);
    if (homayounG) {
        checkRowAccidentals(ctx, homayounG->buildTuning(layout), "Homayoun G",
                            {F, N, N, K, N, N, N, F, N});
    }

    auto navaG = findPreset("nava-g");
    KOOK_CHECK(ctx, navaG != nullptr);
    if (navaG) {
        checkRowAccidentals(ctx, navaG->buildTuning(layout), "Nava G",
                            {K, N, N, N, F, N, N, K, N});
    }

    auto dMajor = findPreset("major-d");
    KOOK_CHECK(ctx, dMajor != nullptr);
    if (dMajor) {
        checkRowAccidentals(ctx, dMajor->buildTuning(layout), "D major",
                            {N, S, N, N, N, S, N, N, S});
    }

    // 4. High always tracks Middle
    Tuning custom(layout);
    custom.setCourseAccidental("M4", Acc::Koron);
    KOOK_CHECK_EQ(ctx, custom.accidentalFor("H4"), Acc::Koron);
    KOOK_CHECK_EQ(ctx, custom.accidentalFor("L4"), Acc::Natural);
    custom.setCourseAccidental("H2", Acc::Sharp);
    KOOK_CHECK_EQ(ctx, custom.accidentalFor("M2"), Acc::Sharp);

    // 5. Gusheh: Delkash in Mahur C -> A koron, B flat
    auto delkash = findGusheh("mahur_delkash");
    KOOK_CHECK(ctx, delkash != nullptr && delkash->verified);
    if (delkash && mahurC) {
        Tuning td = delkash->applyTo(*mahurC, layout);
        checkRowAccidentals(ctx, td, "Mahur C Delkash",
                            {N, N, N, K, F, N, N, N, N});
    }

    // Shekasteh in Mahur C -> E koron, B flat
    auto shekasteh = findGusheh("mahur_shekasteh");
    KOOK_CHECK(ctx, shekasteh != nullptr && shekasteh->verified);
    if (shekasteh && mahurC) {
        Tuning ts = shekasteh->applyTo(*mahurC, layout);
        checkRowAccidentals(ctx, ts, "Mahur C Shekasteh",
                            {K, N, N, N, F, N, N, K, N});
    }

    // Afshari on Shur G -> Shur G with D (5th degree) lowered to koron
    auto afshariG = findPreset("afshari-g");
    KOOK_CHECK(ctx, afshariG != nullptr);
    if (afshariG) {
        checkRowAccidentals(ctx, afshariG->buildTuning(layout), "Afshari G",
                            {F, N, N, K, F, N, K, F, N});
    }

    // 6. Diff: Shur D vs Mahur C -> exactly E and B courses
    auto shurD = findPreset("shur-d");
    KOOK_CHECK(ctx, shurD != nullptr && mahurC != nullptr);
    if (shurD && mahurC) {
        auto diffs = Tuning::diff(shurD->buildTuning(layout), mahurC->buildTuning(layout));
        std::set<std::string> ids;
        for (const auto& d : diffs) {
            ids.insert(d.positionId);
            KOOK_CHECK(ctx, d.letter == Letter::E || d.letter == Letter::B);
        }
        // E courses: L1, L8, M1, M8; B courses: L5, M5 -> 6 entries
        KOOK_CHECK_EQ(ctx, ids.size(), 6u);
        KOOK_CHECK(ctx, ids.count("L1") && ids.count("L5") && ids.count("L8"));
        KOOK_CHECK(ctx, ids.count("M1") && ids.count("M5") && ids.count("M8"));
    }

    // 7. Note formatting (both languages, both schemes)
    auto fEnL = NoteNames::format({Letter::A, Acc::Koron, 4}, Lang::En, NoteScheme::Letter, true);
    KOOK_CHECK_EQ(ctx, fEnL.base, std::string("A"));
    KOOK_CHECK_EQ(ctx, fEnL.accidentalKey, std::string("koron"));

    auto fEnS = NoteNames::format({Letter::G, Acc::Flat, 4}, Lang::En, NoteScheme::Solfege, false);
    KOOK_CHECK_EQ(ctx, fEnS.base, std::string("Sol"));

    auto fFaS = NoteNames::format({Letter::A, Acc::Koron, 4}, Lang::Fa, NoteScheme::Solfege, false);
    KOOK_CHECK_EQ(ctx, fFaS.base, std::string("لا"));
    KOOK_CHECK_EQ(ctx, fFaS.accidentalKey, std::string("koron"));

    // 8. Only confirmed gushehs remain
    KOOK_CHECK(ctx, !allGushehs().empty());
    KOOK_CHECK_EQ(ctx, allGushehs().size(), 17u);
    for (const auto& g : allGushehs()) {
        KOOK_CHECK(ctx, g.verified);
    }
    KOOK_CHECK(ctx, findGusheh("segah_mokhalef") == nullptr);

    // 9. Western counts
    KOOK_CHECK_EQ(ctx, presetsByFamily(PresetFamily::Western).size(), 36u);

    std::cout << "test_theory: " << ctx.checks << " checks, "
              << ctx.failures << " failures\n";
    return ctx.failures == 0 ? 0 : 1;
}
