# Gusheh Tunings & Verification Table

All gusheh entries in Kook are **degree-relative** to their parent dastgah/avaz preset so they transpose cleanly to any tonic.

Only **confirmed** gusheh entries are included in the application. Unconfirmed entries were removed per user request so no speculative or placeholder tunings appear in the UI.

| Parent | Gusheh (EN / FA) | Overrides (degree, shift in quarter-tones) | Shahed / Ist | Source / Notes |
|---|---|---|---|---|
| Shur | Salmak (سلمک) | None | 4 / 1 | Base Shur tuning (Farhat; Persian radif sources) |
| Shur | Shahnaz (شهناز) | None | 4 / 1 | Base Shur tuning; high register (avayesepehr.com) |
| Shur | Qarache (قرچه) | None | 4 / 1 | Base Shur tuning; high register (Persian Wikipedia) |
| Shur | Hosseini (حسینی) | None | 4 / 1 | Base Shur tuning; high register (avayesepehr.com) |
| Abuata | Hejaz (حجاز) | None | 5 / 2 | Base Shur/Abuata tuning (avayesepehr.com) |
| Dashti | Owj (اوج) | None | 5 / 1 | Base Shur/Dashti tuning (upper register) |
| Bayat-e Tork | Ruh-ol-Arvah (روح‌الارواح) | None | 3 / 3 | Base Shur/Bayat-e Tork tuning (navaak.com) |
| Afshari | Araq (عراق) | None (inherits Afshari deg 5 −1) | 5 / 2 | Uses Afshari tuning |
| Homayoun | Bidad (بیداد) | None | 5 / 1 | Base Homayoun tuning (khorshidmusicacademy.com) |
| Homayoun | Shushtari (شوشتری) | None | 4 / 1 | Base Homayoun tuning (avayesepehr.com) |
| Chahargah | Zabol (زابل) | None | 3 / 1 | Base Chahargah tuning |
| Chahargah | Hesar (حصار) | None | 5 / 1 | Base Chahargah tuning (moteghayer notes in melody) |
| Chahargah | Mokhalef (مخالف) | None | 6 / 1 | Base Chahargah tuning (Wikipedia / radifdan.com) |
| Mahur | **Delkash (دلکش)** | **deg 6 −1 (koron), deg 7 −2 (flat)** | 6 / 5 | Persian Wikipedia, radifdan.com, betweenfrets.com, LilyPond `persian.ly` (`\delkashMahur`) |
| Mahur | **Shekasteh (شکسته)** | **deg 3 −1 (koron), deg 7 −2 (flat)** | 5 / 3 | Persian Wikipedia, radifdan.com (Khaleghi) |
| Mahur | Araq (عراق) | None | 5 / 1 | Base Mahur tuning (Payvar radif / mahoor.com) |
| Mahur | Rak (راک) | None | 5 / 1 | Base Mahur tuning (Payvar radif / mahoor.com) |

## Notes on Specific Tunings
- **Delkash in Mahur C:** C, D, E, F, G, **A koron**, **B flat**.
- **Shekasteh in Mahur C:** C, D, **E koron**, F, G, A, **B flat**.
- **Afshari (parent Shur G):** Same as Shur G except 5th degree (**D**) is lowered by koron (**D koron**).
- Note that the `RegisterMask` field in `GushehOverride` supports Low-only or Mid-only overrides if you later add custom register-specific tunings.
