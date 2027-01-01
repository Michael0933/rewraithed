#!/usr/bin/env bash
# Inspect the actual signed APK, including the native library Gradle packaged.
set -euo pipefail

variant=$1
apk=$2
tools="$ANDROID_HOME/build-tools/34.0.0"
case "$variant" in
    mobile) package=org.rewraithed; label=Rewraithed ;;
    ds) package=org.rewraithed.ds; label="Rewraithed DS" ;;
    *) echo "Expected mobile or ds" >&2; exit 2 ;;
esac

"$tools/apksigner" verify "$apk"
metadata=$("$tools/aapt" dump badging "$apk")
grep -F "package: name='$package'" <<< "$metadata"
grep -Fx "application-label:'$label'" <<< "$metadata"
grep -F "launchable-activity: name='org.rewraithed.StartActivity'" <<< "$metadata"
grep -Fx "native-code: 'arm64-v8a'" <<< "$metadata"

library=$(mktemp)
trap 'rm -f "$library"' EXIT
unzip -p "$apk" lib/arm64-v8a/libmain.so > "$library"
readelf -h "$library" | grep -E 'Machine: +AArch64'
exports=$(nm -D --defined-only "$library" | awk '{print $NF}')
grep -Fx SDL_main <<< "$exports"
if [[ $variant == ds ]]; then
    grep -Fx Java_org_rewraithed_ThorPanel_readPlayer <<< "$exports"
    grep -Fx Java_org_rewraithed_RoomMap_readGeometry <<< "$exports"
    grep -Fx Java_org_rewraithed_ThorPanel_selectGlyph <<< "$exports"
    unexpected=Java_org_rewraithed_TouchPad_
else
    grep -Fx Java_org_rewraithed_TouchPad_setActions <<< "$exports"
    unexpected=Java_org_rewraithed_ThorPanel_
fi
if grep -F "$unexpected" <<< "$exports"; then
    echo "Unexpected native controls for $variant" >&2
    exit 1
fi
