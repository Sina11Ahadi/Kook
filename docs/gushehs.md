# Gusheh Tunings & Verification Table

All gusheh entries in Kook are **degree-relative** to their parent dastgah/avaz preset so they transpose cleanly to any tonic.

> **Important:** Per project policy, no unverified microtonal alterations are invented. Entries marked **Unverified** remain at their parent mode's base tuning and appear under an **Experimental / unverified** sub-group in the app until confirmed by a santur player / authoritative radif source.

| Parent | Gusheh (EN / FA) | Overrides (degree, shift in quarter-tones) | Shahed / Ist | Status | Source / Notes |
|---|---|---|---|---|---|
| Shur | Salmak (سلمک) | None | 4 / 1 | Verified | Base Shur tuning (Farhat; Persian radif sources) |
| Shur | Shahnaz (شهناز) | None | 4 / 1 | Verified | Base Shur tuning; high register (avayesepehr.com) |
| Shur | Qarache (قرچه) | None | 4 / 1 | Verified | Base Shur tuning; high register (Persian Wikipedia) |
| Shur | Razavi (رضوی) | None | 4 / 1 | **Unverified** | Confirm upper moteghayer emphasis |
| Shur | Hosseini (حسینی) | None | 4 / 1 | Verified | Base Shur tuning; high register (avayesepehr.com) |
| Abuata | Hejaz (حجاز) | None | 5 / 2 | Verified | Base Shur/Abuata tuning (avayesepehr.com) |
| Dashti | Owj (اوج) | None | 5 / 1 | Verified | Base Shur/Dashti tuning (upper register) |
| Bayat-e Tork | Ruh-ol-Arvah (روح‌الارواح) | None | 3 / 3 | Verified | Base Shur/Bayat-e Tork tuning (navaak.com) |
| Afshari | Araq (عراق) | None (inherits Afshari deg 5 −1) | 5 / 2 | Verified | Uses Afshari tuning |
| Nava | Neyshaburak (نیشابورک) | None | 4 / 1 | **Unverified** | Alterations vary across radifs |
| Homayoun | Chakavak (چکاوک) | None | 4 / 1 | **Unverified** | Confirm any moteghayer note |
| Homayoun | Bidad (بیداد) | None | 5 / 1 | Verified | Base Homayoun tuning (khorshidmusicacademy.com) |
| Homayoun | Shushtari (شوشتری) | None | 4 / 1 | Verified | Base Homayoun tuning (avayesepehr.com) |
| Homayoun | Leyli-o-Majnun (لیلی و مجنون) | None | 4 / 1 | **Unverified** | Needs player confirmation |
| Homayoun | Bakhtiari (بختیاری) | None | 4 / 1 | **Unverified** | Needs player confirmation |
| Bayat-e Esfahan | Bayat-e Raje (بیات راجع) | None | 5 / 3 | **Unverified** | Confirm moteghayer note in your radif |
| Segah | Zabol (زابل) | None | 3 / 1 | **Unverified** | Needs player confirmation |
| Segah | Mokhalef (مخالف) | None | 6 / 1 | **Unverified** | Modulates toward Homayoun-like intervals; varies by radif |
| Segah | Muyeh (مویه) | None | 4 / 1 | **Unverified** | Exact shift varies by radif |
| Segah | Hesar (حصار) | None | 5 / 1 | **Unverified** | Exact shift varies by radif |
| Chahargah | Zabol (زابل) | None | 3 / 1 | Verified | Base Chahargah tuning |
| Chahargah | Hesar (حصار) | None | 5 / 1 | Verified | Base Chahargah tuning (moteghayer notes in melody) |
| Chahargah | Mokhalef (مخالف) | None | 6 / 1 | Verified | Base Chahargah tuning (Wikipedia / radifdan.com) |
| Chahargah | Mansuri (منصوری) | None | 5 / 1 | **Unverified** | Sources note microtonal bridge shifts |
| Mahur | **Delkash (دلکش)** | **deg 6 −1 (koron), deg 7 −2 (flat)** | 6 / 5 | **Verified** | Persian Wikipedia, radifdan.com, betweenfrets.com, LilyPond `persian.ly` (`\delkashMahur`) |
| Mahur | **Shekasteh (شکسته)** | **deg 3 −1 (koron), deg 7 −2 (flat)** | 5 / 3 | **Verified** | Persian Wikipedia, radifdan.com (Khaleghi) |
| Mahur | Araq (عراق) | None | 5 / 1 | Verified | Base Mahur tuning (Payvar radif / mahoor.com) |
| Mahur | Rak (راک) | None | 5 / 1 | Verified | Base Mahur tuning (Payvar radif / mahoor.com) |
| Rast-Panjgah | Panjgah (پنجگاه) | None | 5 / 1 | **Unverified** | Needs player confirmation |
| Rast-Panjgah | Bahr-e Nur (بحر نور) | None | 5 / 1 | **Unverified** | Needs player confirmation |
| Rast-Panjgah | Neyriz (نیریز) | None | 3 / 1 | **Unverified** | 3rd/6th degree may alter by radif |

## Notes on Specific Tunings
- **Delkash in Mahur C:** C, D, E, F, G, **A koron**, **B flat**.
- **Shekasteh in Mahur C:** C, D, **E koron**, F, G, A, **B flat**.
- **Afshari (parent Shur G):** Same as Shur G except 5th degree (**D**) is lowered by koron (**D koron**).
- Note that many santur pieces switch a *single* register (e.g., low brass vs. middle steel) or shift a bridge slightly to achieve moteghayer notes; the `RegisterMask` field in `GushehOverride` already supports Low-only or Mid-only overrides.
