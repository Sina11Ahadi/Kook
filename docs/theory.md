# Santur Tuning Theory & Pitch Model

## 1. Standard 9-Bridge Santur Layout

Kook models the standard 9-bridge santur as **27 playable positions** across **18 courses** of 4 strings each:

| Register | Strings | Position IDs | Pitches (default letters, lowest → highest) |
|---|---|---|---|
| **Low (bam / سیم‌های زرد)** | 9 brass courses | `L1`–`L9` | E3 F3 G3 A3 B3 C4 D4 E4 F4 |
| **Middle (سیم‌های سفید)** | 9 steel courses (right of left bridge) | `M1`–`M9` | E4 F4 G4 A4 B4 C5 D5 E5 F5 |
| **High (پشت خرک)** | Same 9 steel courses (left of left bridge) | `H1`–`H9` | E5 F5 G5 A5 B5 C6 D6 E6 F6 |

### Coupled-Bridge Rule
Each `H_i` and `M_i` shares the **same physical string** divided by the movable left bridge. Therefore:
- High positions **cannot** be tuned independently; their accidental always follows their corresponding Middle course `M_i`.
- If `M_i` is in tune and `H_i` deviates from `2 × f(M_i)` by more than ±4 cents, the bridge is misplaced:
  - **High sharp** → left segment is too short → move bridge **right** (toward the center), then retune `M_i`.
  - **High flat** → left segment is too long → move bridge **left** (toward the edge), then retune `M_i`.

### Shared Nominal Pitches
`L8`/`M1` (E4) and `L9`/`M2` (F4) share the same nominal pitch. In Free mode, Kook highlights **both** matching candidate positions on the santur map.

## 2. Pitch & Microtone System
- **Reference A4:** 440 Hz default (adjustable 415–466 Hz).
- **Accidentals (quarter-tone offset integers):**
  - Double flat `♭♭` = −4
  - Flat `♭` = −2
  - Koron = −1 (**−50 ¢** strict 24-EDO default; adjustable −65 ¢ to −20 ¢)
  - Natural `♮` = 0
  - Sori = +1 (**+50 ¢** strict 24-EDO default)
  - Sharp `♯` = +2
  - Double sharp `♯♯` = +4

## 3. Scale Patterns (quarter-tone steps summing to 24)

| Mode | Steps (quarter tones) | Example (common tonic) |
|---|---|---|
| **Shur (شور)** | `3, 3, 4, 4, 2, 4, 4` | Shur G: G, A‹, B♭, C, D, E♭, F |
| **Nava (نوا)** | `4, 2, 4, 4, 3, 3, 4` | Nava G: G, A, B♭, C, D, E‹, F |
| **Homayoun (همایون)** | `3, 5, 2, 4, 2, 4, 4` | Homayoun G: G, A‹, B, C, D, E♭, F |
| **Bayat-e Esfahan (بیات اصفهان)** | `4, 2, 4, 4, 3, 5, 2` | Esfahan C: C, D, E♭, F, G, A‹, B |
| **Segah (سه‌گاه)** | `4, 3, 4, 3, 3, 4, 3` | Segah A‹: A‹, B‹, C, D, E‹, F, G |
| **Chahargah (چهارگاه)** | `3, 5, 2, 4, 3, 5, 2` | Chahargah C: C, D‹, E, F, G, A‹, B |
| **Mahur / Rast-Panjgah** | `4, 4, 2, 4, 4, 4, 2` | Mahur C: all natural |
| **Western Major** | `4, 4, 2, 4, 4, 4, 2` | All 12 keys |
| **Western Natural Minor** | `4, 2, 4, 4, 2, 4, 4` | All 12 keys |
| **Western Harmonic Minor** | `4, 2, 4, 4, 2, 6, 2` | All 12 keys |

Avazes derived from Shur: **Abuata**, **Dashti**, **Bayat-e Tork** (parent Shur tuning with different *ist*/*shahed*), and **Afshari** (Shur with 5th degree lowered by koron).

Confirmed gusheh tunings are documented in [gushehs.md](gushehs.md).
