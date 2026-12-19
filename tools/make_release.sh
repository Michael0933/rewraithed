#!/usr/bin/env bash
# Builds the Linux release archive of the version CMakeLists.txt names
# (REWRAITHED_VERSION), the counterpart of make_release.ps1's zips:
#   rewraithedv<version>_linux.tar.gz     the Release build
# It holds one folder with Rewraithed-x86_64.AppImage (the launcher, both games,
# Qt, curl and bsdtar) and the empty disc and proto folders. The graphics driver,
# and the games' 32-bit PipeWire and curl, are the player's own. The archive goes
# in build/release-v<version>. Build it on the oldest system it should run on.
#   tools/make_release.sh
#   tools/make_release.sh --no-build      (package the last build)
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
build=$root/build

version=$(sed -n 's/^set(REWRAITHED_VERSION "\(.*\)")$/\1/p' "$root/CMakeLists.txt")
[ -n "$version" ] || { echo "CMakeLists.txt has no REWRAITHED_VERSION" >&2; exit 1; }

if [ "${1:-}" != --no-build ]; then
    cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build "$build"
fi
if [ "$("$build/rewraithed-launcher" --version)" != "Rewraithed $version" ]; then
    echo "build/rewraithed-launcher is not version $version; rebuild it" >&2
    exit 1
fi

tools=$build/release-tools
fetch() {   # name, SHA-256, address
    [ -f "$tools/$1" ] || curl -fsSL --create-dirs -o "$tools/$1" "$3"
    echo "$2  $tools/$1" | sha256sum --check --quiet
    chmod +x "$tools/$1"
}
github=https://github.com/linuxdeploy
fetch linuxdeploy-x86_64.AppImage c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d \
    $github/linuxdeploy/releases/download/1-alpha-20251107-1/linuxdeploy-x86_64.AppImage
fetch linuxdeploy-plugin-qt-x86_64.AppImage 15106be885c1c48a021198e7e1e9a48ce9d02a86dd0a1848f00bdbf3c1c92724 \
    $github/linuxdeploy-plugin-qt/releases/download/1-alpha-20250213-1/linuxdeploy-plugin-qt-x86_64.AppImage

out=$build/release-v$version
name=rewraithedv${version}_linux
rm -rf "$out/AppDir" "${out:?}/$name"
mkdir -p "$out/$name/disc" "$out/$name/proto"

# linuxdeploy looks at usr/bin and usr/lib only, so it leaves the 32-bit games alone
install -D -t "$out/AppDir/usr/games" "$build/rewraithed" "$build/rewraithed-jly14"
lib64() { /sbin/ldconfig -p | awk -v name="$1" '$1 == name && /x86-64/ && !found++ { print $NF }'; }
# curl is loaded at run time; the other two linuxdeploy leaves to the system, where they can be missing
ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 NO_STRIP=1 QMAKE=qmake6 LDAI_OUTPUT="$out/$name/Rewraithed-x86_64.AppImage" \
    "$tools/linuxdeploy-x86_64.AppImage" --appdir "$out/AppDir" \
    -e "$build/rewraithed-launcher" -e "$(command -v bsdtar)" \
    -l "$(lib64 libcurl.so.4)" -l "$(lib64 libOpenGL.so.0)" -l "$(lib64 libgpg-error.so.0)" \
    -d "$root/port/linux/launcher/rewraithed-launcher.desktop" \
    -i "$root/art/rewraithed_discord.png" --icon-filename rewraithed-launcher \
    --plugin qt --output appimage

tar -C "$out" --owner=0 --group=0 -czf "$out/$name.tar.gz" "$name"
ls -l "$out/$name.tar.gz"
