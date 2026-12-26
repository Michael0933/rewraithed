#!/usr/bin/env bash
# Checks a disk image of tools/make_release_macos.sh: the files, the signature, the processor, no
# libraries of Homebrew, and the start of the three programs. Each program gets an empty home
# folder, so the player's settings and discs do not change.
#   tools/verify_release_macos.sh <dmg>
set -euo pipefail
image=${1:?usage: verify_release_macos.sh <dmg>}
folder=$(mktemp -d)
trap 'kill -KILL $(jobs -p) 2>/dev/null || true; hdiutil detach -quiet "$folder/image" 2>/dev/null || true; rm -rf "$folder"' EXIT
fail() { echo "verify_release_macos.sh: $1" >&2; exit 1; }

mkdir "$folder/image"
hdiutil attach -quiet -nobrowse -readonly -mountpoint "$folder/image" "$image"
[ "$(readlink "$folder/image/Applications")" = /Applications ] || fail 'no link to Applications'
[ -s "$folder/image/Read Me.txt" ] || fail 'no Read Me.txt'
ditto "$folder/image/Rewraithed.app" "$folder/Rewraithed.app"
hdiutil detach -quiet "$folder/image"
app=$folder/Rewraithed.app
programs=$app/Contents/MacOS
codesign --verify --deep --strict "$app"
for program in rewraithed-launcher rewraithed rewraithed-jly14; do
    [ "$(lipo -archs "$programs/$program")" = arm64 ] || fail "$program is not for arm64 only"
done
# The libraries that each file loads. LC_ID_DYLIB is a library's own name: it can have Homebrew's
# folder, but nothing reads it. otool fails for the files that are not programs.
libraries=$( (find "$app" -type f -exec otool -l {} + 2>/dev/null || true) |
    awk '$1 == "cmd" { cmd = $2 } $1 == "name" && cmd ~ /_DYLIB$/ && cmd != "LC_ID_DYLIB" { print $2 }' | sort -u)
grep -q libSystem <<< "$libraries" || fail 'otool lists no libraries'
if grep -E '^(/opt/homebrew|/usr/local)/' <<< "$libraries"; then
    fail 'the app needs libraries of Homebrew'
fi
HOME=$folder "$programs/rewraithed-launcher" --version

# The launcher stays open. Without a disc, a game ends with 1, or its message waits for a click.
start() {
    mkdir -p "$folder/$1/Library/Application Support"     # every account has it
    HOME=$folder/$1 DYLD_PRINT_LIBRARIES=1 "$programs/$1" 2> "$folder/$1/errors" &
}
start rewraithed-launcher; launcher=$!
start rewraithed; retail=$!
start rewraithed-jly14; july=$!
sleep 10
kill -KILL $launcher $retail $july 2>/dev/null || true
check() {   # name, process, the exit codes that are good
    local status=0
    wait "$2" || status=$?
    echo "$1: exit code $status"
    grep -v '^dyld\[' "$folder/$1/errors" || true
    # @rpath can lead to Homebrew too
    grep -q '^dyld\[.*/usr/lib/' "$folder/$1/errors" || fail "no list of the libraries $1 loads"
    if grep -E ' (/opt/homebrew|/usr/local)/' "$folder/$1/errors"; then
        fail "$1 loads libraries of Homebrew"
    fi
    [[ " $3 " = *" $status "* ]] || fail "$1 did not run as it should"
}
check rewraithed-launcher $launcher 137
check rewraithed $retail '1 137'
check rewraithed-jly14 $july '1 137'
for game in rewraithed rewraithed-jly14; do
    log="$folder/$game/Library/Application Support/Rewraithed/rewraithed.log"
    cat "$log"
    grep -q 'No Soul Reaver disc found' "$log" || fail "$game does not report the missing disc"
done
codesign --verify --deep --strict "$app"     # a run must not change the app
