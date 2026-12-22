#include "kook/theory/presets.hpp"

namespace kook::theory {

Tuning Preset::buildTuning(const SanturLayout& layout) const {
    auto letterAccs = buildScaleAccidentals(tonicLetter, tonicAcc, mode);
    Tuning t = Tuning::fromScale(letterAccs, layout);

    for (const auto& ov : overrides) {
        if (ov.degree < 1 || ov.degree > 7) continue;
        Letter l = nextLetter(tonicLetter, ov.degree - 1);
        int baseAcc = letterAccs[static_cast<int>(l)];
        t.setLetterAccidental(l, baseAcc + ov.accShift, ov.regs);
    }
    return t;
}

std::vector<Letter> Preset::lettersWithDegree(int degree) const {
    if (degree < 1 || degree > 7) return {};
    return {nextLetter(tonicLetter, degree - 1)};
}

namespace {

std::string tonicTag(Letter l, int acc) {
    static const char* kL[7] = {"c", "d", "e", "f", "g", "a", "b"};
    std::string s = kL[static_cast<int>(l) % 7];
    if (acc == Acc::Flat) s += "b";
    else if (acc == Acc::Koron) s += "k";
    else if (acc == Acc::Sori) s += "s";
    else if (acc == Acc::Sharp) s += "sharp";
    return s;
}

std::string tonicLabelEn(Letter l, int acc) {
    static const char* kSol[7] = {"Do", "Re", "Mi", "Fa", "Sol", "La", "Si"};
    std::string s = kSol[static_cast<int>(l) % 7];
    if (acc == Acc::Flat) s += "b";
    else if (acc == Acc::Koron) s += " koron";
    else if (acc == Acc::Sori) s += " sori";
    else if (acc == Acc::Sharp) s += "#";
    return s;
}

std::string tonicLabelFa(Letter l, int acc) {
    static const char* kSol[7] = {"دو", "ر", "می", "فا", "سل", "لا", "سی"};
    std::string s = kSol[static_cast<int>(l) % 7];
    if (acc == Acc::Flat) s += " بمل";
    else if (acc == Acc::Koron) s += " کرن";
    else if (acc == Acc::Sori) s += " سری";
    else if (acc == Acc::Sharp) s += " دیز";
    return s;
}

std::string westernTonicEn(Letter l, int acc) {
    static const char* kL[7] = {"C", "D", "E", "F", "G", "A", "B"};
    std::string s = kL[static_cast<int>(l) % 7];
    if (acc == Acc::Flat) s += "♭";
    else if (acc == Acc::Sharp) s += "♯";
    return s;
}

Preset makePersian(const std::string& groupId,
                   const std::string& nameEn,
                   const std::string& nameFa,
                   PresetFamily family,
                   Letter tonicL,
                   int tonicA,
                   const Mode& mode,
                   const std::string& parentDastgah,
                   ScaleRoleInfo roles,
                   std::vector<PresetOverride> overrides = {}) {
    Preset p;
    p.id = groupId + "-" + tonicTag(tonicL, tonicA);
    p.groupId = groupId;
    p.nameEn = nameEn + " (" + tonicLabelEn(tonicL, tonicA) + ")";
    p.nameFa = nameFa + " " + tonicLabelFa(tonicL, tonicA);
    p.family = family;
    p.tonicLetter = tonicL;
    p.tonicAcc = tonicA;
    p.mode = mode;
    p.parentDastgahId = parentDastgah;
    p.roles = std::move(roles);
    p.overrides = std::move(overrides);
    return p;
}

Preset makeWestern(const std::string& groupId,
                   const std::string& nameEn,
                   const std::string& nameFa,
                   Letter tonicL,
                   int tonicA,
                   const Mode& mode) {
    Preset p;
    p.id = groupId + "-" + tonicTag(tonicL, tonicA);
    p.groupId = groupId;
    p.nameEn = westernTonicEn(tonicL, tonicA) + " " + nameEn;
    p.nameFa = nameFa + " " + tonicLabelFa(tonicL, tonicA);
    p.family = PresetFamily::Western;
    p.tonicLetter = tonicL;
    p.tonicAcc = tonicA;
    p.mode = mode;
    p.roles = {1, 5, {}, "", ""};
    return p;
}

std::vector<Preset> buildAllPresets() {
    std::vector<Preset> list;

    // ===== 7 DASTGAHS =====
    // Shur: D, G, A, E
    for (Letter t : {Letter::D, Letter::G, Letter::A, Letter::E}) {
        list.push_back(makePersian("shur", "Shur", "شور", PresetFamily::Dastgah,
                                   t, Acc::Natural, Modes::shur(), "",
                                   {1, 4, {5, 6},
                                    "Tonic (shahed varies: 1st or 4th degree; 5th degree often moteghayer)",
                                    "شاهد روی درجه ۱ یا ۴؛ درجه ۵ و ۶ غالباً متغیر"}));
    }

    // Nava: G, D
    for (Letter t : {Letter::G, Letter::D}) {
        list.push_back(makePersian("nava", "Nava", "نوا", PresetFamily::Dastgah,
                                   t, Acc::Natural, Modes::nava(), "",
                                   {1, 4, {6},
                                    "Shahed on 4th degree; 6th degree moteghayer",
                                    "شاهد روی درجه ۴؛ درجه ۶ متغیر"}));
    }

    // Homayoun: G, A, D
    for (Letter t : {Letter::G, Letter::A, Letter::D}) {
        list.push_back(makePersian("homayoun", "Homayoun", "همایون", PresetFamily::Dastgah,
                                   t, Acc::Natural, Modes::homayoun(), "",
                                   {1, 4, {6, 7},
                                    "Shahed on 1st/4th degree; 6th and 7th degrees moteghayer",
                                    "شاهد روی درجه ۱ یا ۴؛ درجه ۶ و ۷ متغیر"}));
    }

    // Segah: A koron, E koron, B koron
    for (Letter t : {Letter::A, Letter::E, Letter::B}) {
        list.push_back(makePersian("segah", "Segah", "سه‌گاه", PresetFamily::Dastgah,
                                   t, Acc::Koron, Modes::segah(), "",
                                   {1, 1, {3, 4},
                                    "Built on a koron tonic; 1st degree is shahed/ist",
                                    "پایه روی نت کرن؛ شاهد و ایست روی درجه ۱"}));
    }

    // Chahargah: C, G, A
    for (Letter t : {Letter::C, Letter::G, Letter::A}) {
        list.push_back(makePersian("chahargah", "Chahargah", "چهارگاه", PresetFamily::Dastgah,
                                   t, Acc::Natural, Modes::chahargah(), "",
                                   {1, 1, {2, 6},
                                    "Symmetrical tetrachords with augmented-like intervals",
                                    "دانگ‌های متقارن با فاصله ۱/۲۵ پرده"}));
    }

    // Mahur: C, F, G, D
    for (Letter t : {Letter::C, Letter::F, Letter::G, Letter::D}) {
        list.push_back(makePersian("mahur", "Mahur", "ماهور", PresetFamily::Dastgah,
                                   t, Acc::Natural, Modes::mahur(), "",
                                   {1, 1, {6, 7},
                                    "Major-like scale; 6th and 7th lower in gushehs like Delkash",
                                    "مشابه گام ماژور؛ درجه ۶ و ۷ در گوشه‌هایی مثل دلکش متغیر"}));
    }

    // Rast-Panjgah: C, F
    for (Letter t : {Letter::C, Letter::F}) {
        list.push_back(makePersian("rast_panjgah", "Rast-Panjgah", "راست‌پنجگاه", PresetFamily::Dastgah,
                                   t, Acc::Natural, Modes::rastPanjgah(), "",
                                   {1, 5, {3, 6, 7},
                                    "Shares Mahur scale with distinct modal emphasis and modulations",
                                    "هم‌کوک با ماهور با محوریت و پرده‌گردانی‌های متفاوت"}));
    }

    // ===== 5 AVAZES =====
    // Bayat-e Esfahan: C, D, G (own mode, 4th degree of Homayoun)
    for (Letter t : {Letter::C, Letter::D, Letter::G}) {
        list.push_back(makePersian("bayat_esfahan", "Bayat-e Esfahan", "بیات اصفهان", PresetFamily::Avaz,
                                   t, Acc::Natural, Modes::bayatEsfahan(), "homayoun",
                                   {1, 3, {6},
                                    "Derived from Homayoun (4th degree as tonic); 6th degree often koron",
                                    "مشتق از همایون (درجه ۴ همایون به عنوان شاهد/ایست)"}));
    }

    // Abuata: parent Shur D, G, A (shahed on 2nd degree of Shur)
    for (Letter t : {Letter::D, Letter::G, Letter::A}) {
        list.push_back(makePersian("abuata", "Abuata", "ابوعطا", PresetFamily::Avaz,
                                   t, Acc::Natural, Modes::shur(), "shur",
                                   {2, 4, {5},
                                    "Avaz of Shur; ist on 2nd degree, shahed on 4th degree of parent Shur",
                                    "آواز مشتق از شور؛ ایست روی درجه ۲ و شاهد روی درجه ۴ شور"}));
    }

    // Dashti: parent Shur D, G, A (shahed on 5th degree of Shur)
    for (Letter t : {Letter::D, Letter::G, Letter::A}) {
        list.push_back(makePersian("dashti", "Dashti", "دشتی", PresetFamily::Avaz,
                                   t, Acc::Natural, Modes::shur(), "shur",
                                   {1, 5, {5},
                                    "Avaz of Shur; shahed on 5th degree of parent Shur (often moteghayer)",
                                    "آواز مشتق از شور؛ شاهد روی درجه ۵ شور"}));
    }

    // Bayat-e Tork (Zand): parent Shur D, G, A (shahed on 3rd degree of Shur)
    for (Letter t : {Letter::D, Letter::G, Letter::A}) {
        list.push_back(makePersian("bayat_tork", "Bayat-e Tork", "بیات ترک", PresetFamily::Avaz,
                                   t, Acc::Natural, Modes::shur(), "shur",
                                   {3, 3, {6},
                                    "Avaz of Shur; shahed/ist on 3rd degree of parent Shur",
                                    "آواز مشتق از شور؛ شاهد و ایست روی درجه ۳ شور"}));
    }

    // Afshari: parent Shur D, G, A (5th degree lowered by koron — standard santur tuning for Afshari)
    for (Letter t : {Letter::D, Letter::G, Letter::A}) {
        list.push_back(makePersian("afshari", "Afshari", "افشاری", PresetFamily::Avaz,
                                   t, Acc::Natural, Modes::shur(), "shur",
                                   {2, 4, {5},
                                    "Avaz of Shur; 5th degree of parent Shur lowered by koron (moteghayer)",
                                    "آواز مشتق از شور؛ درجه ۵ شور معمولاً کرن می‌شود"},
                                   {{5, -1, RegBoth}}));
    }

    // ===== WESTERN KEYS =====
    struct TonicSpec { Letter l; int a; };
    const TonicSpec majorTonics[] = {
        {Letter::C, Acc::Natural},
        {Letter::G, Acc::Natural},
        {Letter::D, Acc::Natural},
        {Letter::A, Acc::Natural},
        {Letter::E, Acc::Natural},
        {Letter::B, Acc::Natural},
        {Letter::F, Acc::Sharp},
        {Letter::D, Acc::Flat},
        {Letter::A, Acc::Flat},
        {Letter::E, Acc::Flat},
        {Letter::B, Acc::Flat},
        {Letter::F, Acc::Natural}
    };
    for (const auto& t : majorTonics) {
        list.push_back(makeWestern("major", "Major", "ماژور", t.l, t.a, Modes::major()));
    }

    const TonicSpec minorTonics[] = {
        {Letter::A, Acc::Natural},
        {Letter::E, Acc::Natural},
        {Letter::B, Acc::Natural},
        {Letter::F, Acc::Sharp},
        {Letter::C, Acc::Sharp},
        {Letter::G, Acc::Sharp},
        {Letter::E, Acc::Flat},
        {Letter::B, Acc::Flat},
        {Letter::F, Acc::Natural},
        {Letter::C, Acc::Natural},
        {Letter::G, Acc::Natural},
        {Letter::D, Acc::Natural}
    };
    for (const auto& t : minorTonics) {
        list.push_back(makeWestern("natural_minor", "Natural Minor", "مینور طبیعی", t.l, t.a, Modes::naturalMinor()));
    }
    for (const auto& t : minorTonics) {
        list.push_back(makeWestern("harmonic_minor", "Harmonic Minor", "مینور هارمونیک", t.l, t.a, Modes::harmonicMinor()));
    }

    return list;
}

} // namespace

const std::vector<Preset>& allPresets() {
    static const std::vector<Preset> kPresets = buildAllPresets();
    return kPresets;
}

const Preset* findPreset(const std::string& id) {
    for (const auto& p : allPresets()) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

std::vector<Preset> presetsByFamily(PresetFamily family) {
    std::vector<Preset> out;
    for (const auto& p : allPresets()) {
        if (p.family == family) out.push_back(p);
    }
    return out;
}

} // namespace kook::theory
