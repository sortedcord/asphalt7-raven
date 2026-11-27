#!/bin/sh
# Checks that the tools needed to build Raven and prepare the game are installed, and prints the packages for common distributions.
. "$(dirname -- "$0")/common.sh"
missing=""
for tool in git cmake gcc g++ clang python3 bison patch widl pkg-config x86_64-w64-mingw32-gcc i686-w64-mingw32-gcc unzip cabextract curl; do
	command -v "$tool" >/dev/null 2>&1 || missing="$missing $tool"
done
for module in wayland-client xkbcommon pixman-1 freetype2 vulkan; do
	pkg-config --exists "$module" 2>/dev/null || missing="$missing $module(dev)"
done
if [ -z "$missing" ]; then
	echo "All build dependencies are installed."
	exit 0
fi
echo "Missing:$missing"
cat <<'LIST'

Packages that provide them:

  Arch Linux:     sudo pacman -S --needed git cmake gcc clang python bison patch wine pkgconf mingw-w64-gcc unzip cabextract \
                    curl wayland libxkbcommon pixman freetype2 vulkan-icd-loader vulkan-headers
  Fedora:         sudo dnf install git cmake gcc-c++ clang python3 bison patch wine-devel pkgconf mingw64-gcc mingw64-gcc-c++ \
                    mingw32-gcc mingw32-gcc-c++ unzip cabextract curl wayland-devel libxkbcommon-devel pixman-devel \
                    freetype-devel vulkan-loader-devel vulkan-headers
  Debian, Ubuntu: sudo apt install git cmake g++ clang python3 bison patch wine64-tools pkg-config mingw-w64 unzip cabextract \
                    curl libwayland-dev libxkbcommon-dev libpixman-1-dev libfreetype-dev libvulkan-dev

widl, the interface compiler, comes with Wine's development files.
LIST
exit 1
