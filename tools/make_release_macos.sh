#!/usr/bin/env bash
# Builds the macOS disk image of the version CMakeLists.txt names
# (REWRAITHED_VERSION), the counterpart of make_release.sh's archive:
#   rewraithedv<version>_macos.dmg           a Release build
#   rewraithedv<version>_debug-macos.dmg     a Debug build
# It holds Rewraithed.app (the launcher, both games, and the libraries they need),
# a link to the Applications folder and Read Me.txt. The app has its disc and proto
# folders in Application Support. The image goes in release-v<version> in the build
# folder. Build it on the oldest system it should run on.
#   tools/make_release_macos.sh
#   tools/make_release_macos.sh --no-build                  (package the last build)
#   tools/make_release_macos.sh --no-build build/debug      (another build folder)
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
package_only=
if [ "${1:-}" = --no-build ]; then
    package_only=1
    shift
fi
case ${1:-} in -*) echo "usage: make_release_macos.sh [--no-build] [build folder]" >&2; exit 1 ;; esac
build=${1:-$root/build}

version=$(sed -n 's/^set(REWRAITHED_VERSION "\(.*\)")$/\1/p' "$root/CMakeLists.txt")
[ -n "$version" ] || { echo "CMakeLists.txt has no REWRAITHED_VERSION" >&2; exit 1; }

if [ -z "$package_only" ]; then
    cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build "$build"
fi
if [ "$("$build/rewraithed-launcher" --version)" != "Rewraithed $version" ]; then
    echo "$build/rewraithed-launcher is not version $version; rebuild it" >&2
    exit 1
fi

kind=
if grep -q '^CMAKE_BUILD_TYPE:.*=Debug$' "$build/CMakeCache.txt"; then
    kind=debug-
fi
out=$build/release-v$version
image=$out/rewraithedv${version}_${kind}macos.dmg
folder=$out/dmg
app=$folder/Rewraithed.app
icons=$out/Rewraithed.iconset
rm -rf "$folder" "$icons" "$image"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources" "$icons"
cp "$build/rewraithed-launcher" "$build/rewraithed" "$build/rewraithed-jly14" "$app/Contents/MacOS"
cp "$build/Info.plist" "$app/Contents"
cp "$root/LICENSE" "$app/Contents/Resources"
# sips writes no .icns file of this size
sips -z 1024 1024 "$root/art/Rewraithed_Launcher.png" --out "$icons/icon_512x512@2x.png"
iconutil -c icns "$icons" -o "$app/Contents/Resources/Rewraithed.icns"
macdeployqt "$app" -no-codesign     # it signs files, then changes them

# The app needs the newest of the systems that its files need
system=$(find "$app" -type f -exec otool -l {} + 2>/dev/null | awk '$1 == "minos" { print $2 }' | sort -V | tail -1)
plutil -replace LSMinimumSystemVersion -string "$system" "$app/Contents/Info.plist"

# Apple needs the signatures of the inner files first
find "$app/Contents/PlugIns" -name '*.dylib' -exec codesign --force --sign - {} +
codesign --force --sign - "$app"/Contents/Frameworks/* "$app"/Contents/MacOS/rewraithed{,-jly14}
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"

ln -s /Applications "$folder/Applications"
cp "$root/port/macos/launcher/Read Me.txt" "$folder"
# On GitHub's machines, hdiutil can fail with "Resource busy"
for try in 1 2 3; do
    hdiutil create -volname "Rewraithed $version" -srcfolder "$folder" -format UDZO -ov "$image" && break
    [ $try != 3 ] || exit 1
    sleep 5
done
hdiutil verify -quiet "$image"
echo "for macOS $system and newer:"
ls -l "$image"
