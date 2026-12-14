#!/usr/bin/env bash
set -e

# 1. Install build tools and graphics/imaging dependencies (Ubuntu / Debian)
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    pkg-config \
    libgl1-mesa-dev \
    libglew-dev \
    libglfw3-dev \
    libjxl-dev \
    libturbojpeg0-dev \
    libglm-dev

# NOTE: CMakeLists.txt requires libturbojpeg >= 3.0.
# If your distro's libturbojpeg0-dev is older than 3.0 (e.g., Ubuntu 22.04 ships 2.1.x),
# install official libjpeg-turbo 3.x binaries into /opt/libjpeg-turbo from:
# https://github.com

# 2. (Optional) Register rjp as a desktop image viewer
# Uncomment the lines below after installing the 'rjp' binary to /usr/local/bin or /usr/bin:
#
# mkdir -p ~/.local/share/applications
# cat << 'EOF' > ~/.local/share/applications/jpviewer.desktop
# [Desktop Entry]
# Type=Application
# Name=JPViewer
# Comment=High-performance OpenGL image viewer
# Exec=rjp %f
# Terminal=false
# Categories=Graphics;Viewer;
# MimeType=image/jpeg;image/jxl;application/dicom;
# EOF
#
# update-desktop-database ~/.local/share/applications/
# xdg-mime default jpviewer.desktop image/jpeg
