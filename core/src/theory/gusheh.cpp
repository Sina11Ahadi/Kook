#include "kook/theory/gusheh.hpp"

namespace kook::theory {

Tuning Gusheh::applyTo(const Preset& parentPreset, const SanturLayout& layout) const {
    Tuning t = parentPreset.buildTuning(layout);
    auto baseAccs = buildScaleAccidentals(parentPreset.tonicLetter, parentPreset.tonicAcc, parentPreset.mode);

    // Account for any preset-level overrides (e.g. Afshari's lowered 5th degree)
    for (const auto& ov : overrides) {
        if (ov.degree < 1 || ov.degree > 7) continue;
        Letter l = nextLetter(parentPreset.tonicLetter, ov.degree - 1);
        int currentAcc = baseAccs[static_cast<int>(l)];
        for (const auto& pov : parentPreset.overrides) {
            if (pov.degree == ov.degree && (pov.regs & ov.regs)) {
                currentAcc += pov.accShift;
            }
        }
        t.setLetterAccidental(l, currentAcc + ov.accShift, ov.regs);
    }
    return t;
}

namespace {

std::vector<Gusheh> buildAllGushehs() {
    return {
        // ===== SHUR =====
        {"shur_salmak", "Salmak", "سلمک", "shur", {},
         4, 1, true,
         "Standard Shur tuning; no retuning required on santur (Farhat; Persian radif sources).",
         "Early gusheh in Shur; uses standard Shur tuning.",
         "از گوشه‌های ابتدایی دستگاه شور؛ با همان کوک پایه شور اجرا می‌شود."},
        {"shur_shahnaz", "Shahnaz", "شهناز", "shur", {},
         4, 1, true,
         "Standard Shur tuning; high-register gusheh (santur method / avayesepehr.com).",
         "Upper-register gusheh in Shur; no retuning needed.",
         "از گوشه‌های اوج دستگاه شور؛ بدون نیاز به تغییر کوک."},
        {"shur_qarache", "Qarache", "قرچه", "shur", {},
         4, 1, true,
         "Standard Shur tuning; high-register gusheh (Persian Wikipedia / santur method).",
         "Upper-register gusheh in Shur; no retuning needed.",
         "گوشه اوج در شور؛ با همان کوک پایه شور اجرا می‌شود."},
        {"shur_razavi", "Razavi", "رضوی", "shur", {},
         4, 1, false,
         "Needs confirmation: some radifs emphasize upper moteghayer notes; kept at base Shur tuning.",
         "Experimental: base Shur tuning (no unverified alterations applied).",
         "نیاز به بررسی نوازنده: با کوک پایه شور تعریف شده است."},
        {"shur_hosseini", "Hosseini", "حسینی", "shur", {},
         4, 1, true,
         "Standard Shur tuning; upper-register gusheh (avayesepehr.com / radif sources).",
         "Culminating high-register gusheh of Shur.",
         "گوشه اوج در دستگاه شور؛ هم‌کوک با پایه شور."},

        // ===== AVAZES OF SHUR =====
        {"abuata_hejaz", "Hejaz", "حجاز", "abuata", {},
         5, 2, true,
         "Standard Shur/Abuata tuning on santur (avayesepehr.com / radif sources).",
         "Signature gusheh of Abuata; uses parent Shur tuning.",
         "گوشه اصلی و پرکاربرد ابوعطا؛ با کوک پایه شور."},
        {"dashti_owj", "Owj", "اوج", "dashti", {},
         5, 1, true,
         "Standard Shur/Dashti tuning (upper register).",
         "High-register section of Dashti; same tuning as Dashti.",
         "بخش اوج در آواز دشتی؛ هم‌کوک با دشتی."},
        {"bayat_tork_ruh_ol_arvah", "Ruh-ol-Arvah", "روح‌الارواح", "bayat_tork", {},
         3, 3, true,
         "Standard Shur/Bayat-e Tork tuning (navaak.com / santur method).",
         "Lyrical gusheh in Bayat-e Tork; uses parent Shur tuning.",
         "گوشه لطیف در بیات ترک؛ هم‌کوک با پایه شور."},
        {"afshari_araq", "Araq", "عراق", "afshari", {},
         5, 2, true,
         "Uses Afshari tuning (Shur with 5th degree lowered by koron).",
         "High-register gusheh in Afshari.",
         "گوشه اوج در آواز افشاری؛ با همان کوک افشاری."},

        // ===== NAVA =====
        {"nava_neyshaburak", "Neyshaburak", "نیشابورک", "nava", {},
         4, 1, false,
         "Unverified: alterations vary across radifs; kept at base Nava tuning for review.",
         "Experimental: base Nava tuning (review alterations if needed).",
         "آزمایشی / نیاز به بررسی: با کوک پایه نوا."},

        // ===== HOMAYOUN =====
        {"homayoun_chakavak", "Chakavak", "چکاوک", "homayoun", {},
         4, 1, false,
         "Unverified: kept at base Homayoun tuning; please confirm any moteghayer alteration.",
         "Experimental: base Homayoun tuning.",
         "آزمایشی / نیاز به بررسی: با کوک پایه همایون."},
        {"homayoun_bidad", "Bidad", "بیداد", "homayoun", {},
         5, 1, true,
         "Standard Homayoun tuning; climactic gusheh shifting emphasis to upper degrees (khorshidmusicacademy.com).",
         "Major high-register gusheh of Homayoun; standard Homayoun tuning.",
         "گوشه اوج باشکوه همایون؛ با کوک پایه همایون."},
        {"homayoun_shushtari", "Shushtari", "شوشتری", "homayoun", {},
         4, 1, true,
         "Standard Homayoun tuning on santur (santur method / avayesepehr.com).",
         "Famous gusheh/avaz associated with Homayoun; uses Homayoun tuning.",
         "گوشه مشهور همایون؛ معمولاً با کوک همایون اجرا می‌شود."},
        {"homayoun_leyli_majnun", "Leyli-o-Majnun", "لیلی و مجنون", "homayoun", {},
         4, 1, false,
         "Unverified: kept at base Homayoun tuning for player review.",
         "Experimental: base Homayoun tuning.",
         "آزمایشی / نیاز به بررسی: با کوک پایه همایون."},
        {"homayoun_bakhtiari", "Bakhtiari", "بختیاری", "homayoun", {},
         4, 1, false,
         "Unverified: kept at base Homayoun tuning for player review.",
         "Experimental: base Homayoun tuning.",
         "آزمایشی / نیاز به بررسی: با کوک پایه همایون."},

        // ===== BAYAT-E ESFAHAN =====
        {"esfahan_bayat_raje", "Bayat-e Raje", "بیات راجع", "bayat_esfahan", {},
         5, 3, false,
         "Unverified: kept at base Bayat-e Esfahan tuning; confirm moteghayer note in your radif.",
         "Experimental: base Bayat-e Esfahan tuning.",
         "آزمایشی / نیاز به بررسی: با کوک پایه بیات اصفهان."},

        // ===== SEGAH =====
        {"segah_zabol", "Zabol", "زابل", "segah", {},
         3, 1, false,
         "Unverified: Segah Zabol often uses base Segah tuning with altered emphasis; confirm with player.",
         "Experimental: base Segah tuning.",
         "آزمایشی / نیاز به بررسی: با کوک پایه سه‌گاه."},
        {"segah_mokhalef", "Mokhalef", "مخالف", "segah", {},
         6, 1, false,
         "Unverified: Mokhalef in Segah modulates toward Homayoun-like intervals; exact retuning varies by radif.",
         "Experimental: base Segah tuning (no unverified retuning applied).",
         "آزمایشی / نیاز به بررسی: بدون تغییر کوک تأییدنشده."},
        {"segah_muyeh", "Muyeh", "مویه", "segah", {},
         4, 1, false,
         "Unverified: exact accidental shift varies across radifs; kept at base Segah tuning.",
         "Experimental: base Segah tuning.",
         "آزمایشی / نیاز به بررسی: با کوک پایه سه‌گاه."},
        {"segah_hesar", "Hesar", "حصار", "segah", {},
         5, 1, false,
         "Unverified: modulation varies across radifs; kept at base Segah tuning.",
         "Experimental: base Segah tuning.",
         "آزمایشی / نیاز به بررسی: با کوک پایه سه‌گاه."},

        // ===== CHAHARGAH =====
        {"chahargah_zabol", "Zabol", "زابل", "chahargah", {},
         3, 1, true,
         "Standard Chahargah tuning; shifts focus to 3rd degree.",
         "Uses standard Chahargah tuning.",
         "با همان کوک پایه چهارگاه اجرا می‌شود."},
        {"chahargah_hesar", "Hesar", "حصار", "chahargah", {},
         5, 1, true,
         "Standard Chahargah base; note that melodic passages may use moteghayer notes (Wikipedia / sornaz.com).",
         "High-register modulation in Chahargah (base tuning).",
         "گوشه حصار چهارگاه (کوک پایه؛ برخی نت‌ها در ملودی متغیرند)."},
        {"chahargah_mokhalef", "Mokhalef", "مخالف", "chahargah", {},
         6, 1, true,
         "Standard Chahargah tuning; shifts tonal center to 6th degree (Wikipedia / radifdan.com).",
         "Climactic gusheh on the 6th degree of Chahargah.",
         "گوشه اوج چهارگاه روی درجه ۶؛ با کوک پایه چهارگاه."},
        {"chahargah_mansuri", "Mansuri", "منصوری", "chahargah", {},
         5, 1, false,
         "Unverified: some sources describe microtonal shifts in Mansuri (placing it closer to Homayoun/Chahargah bridge).",
         "Experimental: base Chahargah tuning.",
         "آزمایشی / نیاز به بررسی: با کوک پایه چهارگاه."},

        // ===== MAHUR =====
        {"mahur_delkash", "Delkash", "دلکش", "mahur",
         {{6, -1, RegBoth}, {7, -2, RegBoth}},
         6, 5, true,
         "Verified: 6th degree lowered to koron and 7th degree to flat (e.g. Mahur C -> A koron, B flat). Sources: Persian Wikipedia, radifdan.com, betweenfrets.com, LilyPond persian.ly (\\delkashMahur).",
         "Major modulation in Mahur toward Shur on the 5th degree: deg 6 koron, deg 7 flat.",
         "پرده‌گردانی اصلی ماهور به مایه شور روی درجه پنجم: درجه ۶ کرن و درجه ۷ بمل."},
        {"mahur_shekasteh", "Shekasteh", "شکسته", "mahur",
         {{3, -1, RegBoth}, {7, -2, RegBoth}},
         5, 3, true,
         "Verified: 3rd degree lowered to koron and 7th degree to flat (e.g. Mahur C -> E koron, B flat). Sources: Persian Wikipedia, radifdan.com (Khaleghi).",
         "Expressive modulation in Mahur: deg 3 koron, deg 7 flat.",
         "مدگردی احساسی ماهور: درجه ۳ کرن و درجه ۷ بمل."},
        {"mahur_araq", "Araq", "عراق", "mahur", {},
         5, 1, true,
         "Standard Mahur tuning; upper-register gusheh (mahoor.com / Payvar radif).",
         "Upper-register gusheh of Mahur; standard Mahur tuning.",
         "گوشه اوج ماهور؛ هم‌کوک با پایه ماهور."},
        {"mahur_rak", "Rak", "راک", "mahur", {},
         5, 1, true,
         "Standard Mahur tuning; high-register gusheh (mahoor.com / Payvar radif).",
         "Upper-register gusheh of Mahur; standard Mahur tuning.",
         "گوشه اوج ماهور؛ هم‌کوک با پایه ماهور."},

        // ===== RAST-PANJGAH =====
        {"rast_panjgah_panjgah", "Panjgah", "پنجگاه", "rast_panjgah", {},
         5, 1, false,
         "Unverified: kept at base Rast-Panjgah tuning for review.",
         "Experimental: base Rast-Panjgah tuning.",
         "آزمایشی / نیاز به بررسی: با کوک پایه راست‌پنجگاه."},
        {"rast_panjgah_bahr_e_nur", "Bahr-e Nur", "بحر نور", "rast_panjgah", {},
         5, 1, false,
         "Unverified: kept at base Rast-Panjgah tuning for review.",
         "Experimental: base Rast-Panjgah tuning.",
         "آزمایشی / نیاز به بررسی: با کوک پایه راست‌پنجگاه."},
        {"rast_panjgah_neyriz", "Neyriz", "نیریز", "rast_panjgah", {},
         3, 1, false,
         "Unverified: Neyriz sometimes alters the 3rd/6th degree depending on radif; kept at base tuning.",
         "Experimental: base Rast-Panjgah tuning.",
         "آزمایشی / نیاز به بررسی: با کوک پایه راست‌پنجگاه."}
    };
}

} // namespace

const std::vector<Gusheh>& allGushehs() {
    static const std::vector<Gusheh> kGushehs = buildAllGushehs();
    return kGushehs;
}

std::vector<Gusheh> gushehsForGroup(const std::string& parentGroupId) {
    std::vector<Gusheh> out;
    for (const auto& g : allGushehs()) {
        if (g.parentGroupId == parentGroupId) out.push_back(g);
    }
    return out;
}

const Gusheh* findGusheh(const std::string& id) {
    for (const auto& g : allGushehs()) {
        if (g.id == id) return &g;
    }
    return nullptr;
}

} // namespace kook::theory
