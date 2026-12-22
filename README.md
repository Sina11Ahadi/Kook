# Kook (کوک) — Santur Tuner

A cross-platform-ready musical instrument tuner and live spectrum analyzer specialized for the **9-bridge Persian santur**, built with a pure C++17 DSP/theory core and a Qt 6 / QML desktop interface.

## Features
- **9-bridge santur map (27 positions):** Low brass (`L1`–`L9`), Middle steel (`M1`–`M9`), and High register (`H1`–`H9`). High strings automatically follow their coupled Middle string.
- **Strict 24-EDO microtones by default:** Koron = −50 ¢, Sori = +50 ¢ (adjustable in Settings).
- **Persian dastgahs, avazes & confirmed gushehs:**
  - 7 dastgahs (*Shur, Nava, Homayoun, Segah, Chahargah, Mahur, Rast-Panjgah*)
  - 5 avazes (*Bayat-e Esfahan, Abuata, Dashti, Bayat-e Tork, Afshari*)
  - 17 confirmed gusheh entries (see [docs/gushehs.md](docs/gushehs.md))
- **Western keys:** all 12 major, natural minor, and harmonic minor keys.
- **Bilingual UI & dual note naming:** runtime toggle between **English / فارسی** (with RTL mirroring and bundled Vazirmatn OFL font) and **Solfège (Do Re Mi / دو ر می) / Letters (C D E)**.
- **Santur-specialized DSP:**
  - McLeod Pitch Method (NSDF via FFT) + YIN octave-error disambiguation + Hann-windowed DTFT fundamental refinement (±1 ¢ accuracy across E3–F6 even with stiff-string inharmonicity).
  - Attack transient blanking (40 ms) and sustain hold.
  - **4-string unison beat meter:** detects amplitude-modulation beating and estimates string spread in cents.
  - **Ambiguous pitch handling:** highlights both `L8`/`M1` (E4) and `L9`/`M2` (F4) when detected.
- **Modes:** Free auto-detect (or click any course to lock), **Guided** tuning (`L1`–`L9` → `M1`–`M9` → `H1`–`H9` bridge-placement check with left/right advice), **Retune Diff** (shows only courses that change between presets with ↑/↓ arrows), reference pluck tone (with loop), and collapsible live log-frequency spectrum view with target harmonic markers.

## Build & Run on Ubuntu 24.04

Install Qt 6 dependencies (once):
```bash
bash scripts/install-deps-ubuntu.sh
```

Configure, build, and run tests:
```bash
cmake -S . -B build
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
```

Launch the desktop app:
```bash
./build/app/kook
```

Force Persian RTL from the command line (optional):
```bash
KOOK_LANG=fa ./build/app/kook
```

## CLI Audio Analyzer
Analyze a mono or stereo WAV recording (PCM16 or Float32):
```bash
./build/tools/kook_analyze path/to/recording.wav --preset shur-g --a4 440 --koron -50
```

## Install / Packaging on Linux
Install locally into `~/.local`:
```bash
cmake --install build --prefix ~/.local
```

Build a `.deb` package with CPack:
```bash
cd build && cpack -G DEB
```

## Future Cross-Platform Ports
The DSP and music-theory library (`core/`) has **zero Qt dependencies** and compiles cleanly as standard C++17:
- **Windows:** build with MSVC/MinGW + Qt 6 (Quick, QuickControls2, Multimedia) and package with `windeployqt`.
- **Android:** build with the Qt for Android kit (Qt ≥ 6.5 recommended to request `RECORD_AUDIO` cleanly via `QPermission`). The QML interface already uses responsive `GridLayout` / `RowLayout` / `ColumnLayout` with an adaptive wide-vs-narrow breakpoint at 960 px.

## Fonts & Assets
Bundles **Vazirmatn** (SIL Open Font License) for crisp Persian and Latin typography. Falls back to system `Noto Sans Arabic` if needed.
