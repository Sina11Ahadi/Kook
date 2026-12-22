#!/usr/bin/env bash
set -euo pipefail

echo "Installing Qt 6 development packages and audio plugins for Kook (Ubuntu 24.04)..."
sudo apt update
sudo apt install -y \
  qt6-base-dev \
  qt6-declarative-dev \
  qt6-multimedia-dev \
  qt6-tools-dev \
  qt6-tools-dev-tools \
  qt6-l10n-tools \
  qml6-module-qtquick \
  qml6-module-qtquick-controls \
  qml6-module-qtquick-layouts \
  qml6-module-qtquick-window \
  qml6-module-qtquick-templates \
  qml6-module-qtqml-workerscript \
  qml6-module-qtquick-dialogs \
  libgl-dev \
  gstreamer1.0-plugins-good \
  gstreamer1.0-pulseaudio \
  alsa-utils

echo "Done! You can now build the Kook GUI app with CMake."
