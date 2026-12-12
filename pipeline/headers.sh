#!/usr/bin/env bash
# Local headers for a Debian 13 image with Embree runtime only.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/include
test -f /usr/include/embree4/rtcore.h && exit 0
pkg=build/embree.deb
curl -fsSL 'https://deb.debian.org/debian/pool/main/e/embree/libembree-dev_4.3.3+dfsg-1_amd64.deb' -o "$pkg"
echo "674a8b3d1a00612f46730da29f4cc146267b4917bbf0242113d0568429e78726  $pkg" | sha256sum -c -
dpkg-deb -x "$pkg" build/deb
cp -r build/deb/usr/include/embree4 build/include/
