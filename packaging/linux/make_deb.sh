#!/usr/bin/env bash
# Build a Debian package for img2spec_video.
# Usage: packaging/linux/make_deb.sh <exe> <version> <out.deb>
set -euo pipefail

exe="${1:?exe path required}"
version="${2:?version required}"
out="${3:?output deb path required}"

arch="${DEB_ARCH:-$(dpkg --print-architecture)}"
root="$(mktemp -d)"
trap 'rm -rf "$root"' EXIT

mkdir -p "$root/DEBIAN" "$root/usr/bin" "$root/usr/share/doc/img2spec_video"
install -m 755 "$exe" "$root/usr/bin/img2spec_video"
for f in readme.md README_ru.md CHANGELOG.md; do
    if [ -f "$f" ]; then
        install -m 644 "$f" "$root/usr/share/doc/img2spec_video/$f"
    fi
done

cat > "$root/DEBIAN/control" <<EOF
Package: img2spec-video
Version: $version
Section: graphics
Priority: optional
Architecture: $arch
Depends: libsdl2-2.0-0, libgtk-3-0, libgl1
Maintainer: nodeus <https://github.com/nodeus/img2spec_video>
Homepage: https://github.com/nodeus/img2spec_video
Description: Image Spectrumizer fork with video, keyframes and batch pipeline
 Converts images and video frames to ZX Spectrum, ZX3x64, ZX HalfTile and
 Commodore 64 formats. Includes GUI (SDL2 + OpenGL + ImGui docking), custom
 palettes, keyframe interpolation, async preview and a parallel --pipe mode.
EOF

dpkg-deb --build --root-owner-group "$root" "$out"
