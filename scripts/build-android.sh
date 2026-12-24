#!/usr/bin/env bash
set -euo pipefail

# Local Android APK build script for Kook.
# Required environment variables:
#   QT_ANDROID_DIR   - Path to Qt for Android kit (e.g. ~/Qt/6.8.1/android_arm64_v8a)
#   QT_HOST_DIR      - Path to matching desktop Qt kit (e.g. ~/Qt/6.8.1/gcc_64)
#   ANDROID_SDK_ROOT - Path to Android SDK
#   ANDROID_NDK_ROOT - Path to Android NDK (e.g. $ANDROID_SDK_ROOT/ndk/26.1.10909125)
# Optional:
#   ANDROID_ABI      - Target ABI (default: arm64-v8a)
#   BUILD_DIR        - Output build directory (default: build-android)

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ANDROID_ABI="${ANDROID_ABI:-arm64-v8a}"
BUILD_DIR="${BUILD_DIR:-${ROOT_DIR}/build-android}"

for var in QT_ANDROID_DIR QT_HOST_DIR ANDROID_SDK_ROOT ANDROID_NDK_ROOT; do
  if [[ -z "${!var:-}" ]]; then
    echo "Error: $var is not set." >&2
    echo "See README.md for required Android SDK/NDK and Qt for Android setup." >&2
    exit 1
  fi
done

QT_CMAKE="${QT_ANDROID_DIR}/bin/qt-cmake"
if [[ ! -x "${QT_CMAKE}" ]]; then
  echo "Error: qt-cmake not found at ${QT_CMAKE}" >&2
  exit 1
fi

echo "Configuring Kook for Android (${ANDROID_ABI})..."
"${QT_CMAKE}" -S "${ROOT_DIR}" -B "${BUILD_DIR}" \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DQT_HOST_PATH="${QT_HOST_DIR}" \
  -DANDROID_SDK_ROOT="${ANDROID_SDK_ROOT}" \
  -DANDROID_NDK_ROOT="${ANDROID_NDK_ROOT}" \
  -DANDROID_ABI="${ANDROID_ABI}" \
  -DKOOK_BUILD_TESTS=OFF \
  -DKOOK_BUILD_TOOLS=OFF

echo "Building APK..."
cmake --build "${BUILD_DIR}" --target apk -j"$(nproc)"

echo "Done! APKs generated under ${BUILD_DIR}/app/android-build/build/outputs/apk/:"
find "${BUILD_DIR}/app/android-build/build/outputs/apk" -name "*.apk" 2>/dev/null || true
