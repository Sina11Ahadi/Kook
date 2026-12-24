# Kook (کوک) — Santur Tuner

A cross-platform musical instrument tuner and live spectrum analyzer specialized for the **9-bridge Persian santur**, built with a pure C++17 DSP/theory core and a responsive Qt 6 / QML interface for **Ubuntu desktop** and **Android**.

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
- **Guided Tuning with persistent checkpoint:** steps through `L1`–`L9` → `M1`–`M9` → `H1`–`H9` bridge-placement check, auto-advances after 1 s within ±3 ¢, and saves/resumes your latest progress across restarts.
- **Desktop & mobile layouts:**
  - Wide desktop layout (`≥ 980 px`) with top mode tabs, expanded preset bar, side-by-side gauge & map, and live spectrum.
  - Compact mobile layout (`< 720 px`) with a slim top bar, thumb-friendly bottom navigation bar, collapsible preset picker (2-column grid), tap-to-inspect `↔` bridge status strip, runtime `RECORD_AUDIO` permission handling, and keep-screen-on on Android.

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

Force Persian RTL or test a mobile window size:
```bash
KOOK_LANG=fa ./build/app/kook
./build/app/kook --size 390x844
```

Install locally to `~/.local` (adds app drawer entry named **Kook** / **کوک**):
```bash
cmake --install build --prefix ~/.local
```

Build a `.deb` package locally:
```bash
cd build && cpack -G DEB
```

## Build for Android

Requires Android SDK, NDK `26.1.10909125`, JDK 17, and Qt 6.5+ for Android (`android_arm64_v8a` + matching desktop host kit, with `qtmultimedia`).

```bash
export QT_ANDROID_DIR=~/Qt/6.8.1/android_arm64_v8a
export QT_HOST_DIR=~/Qt/6.8.1/gcc_64
export ANDROID_SDK_ROOT=~/Android/Sdk
export ANDROID_NDK_ROOT=~/Android/Sdk/ndk/26.1.10909125
bash scripts/build-android.sh
```

## Dual-Platform GitHub Releases (Ubuntu + Android)

[`.github/workflows/release.yml`](.github/workflows/release.yml) automatically builds both:
- `kook-<version>-ubuntu-amd64.deb`
- `kook-<version>-android-arm64.apk`

On every push/PR to `main`, both artifacts are uploaded to the workflow run. Pushing a version tag creates a GitHub Release with both binaries attached:
```bash
git tag v0.1.0
git push origin v0.1.0
```

**Optional Android release signing:** add these GitHub repository secrets if you want your APK signed with your own release keystore (otherwise CI signs it with an ad-hoc debug key so it can still be sideloaded immediately):
- `ANDROID_KEYSTORE_BASE64`
- `ANDROID_KEYSTORE_PASS`
- `ANDROID_KEY_ALIAS`
- `ANDROID_KEY_PASS`

## CLI Audio Analyzer
Analyze a mono or stereo WAV recording (PCM16 or Float32):
```bash
./build/tools/kook_analyze path/to/recording.wav --preset shur-g --a4 440 --koron -50
```

## Fonts & Assets
Bundles **Vazirmatn** (SIL Open Font License) for crisp Persian and Latin typography. Falls back to system `Noto Sans Arabic` if needed.
