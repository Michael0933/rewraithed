#!/usr/bin/env bash
# Runs tools/publish_release.sh in a scratch repository with a stand-in for gh: which files a
# release gets, and when nothing goes out. Called from ctest, and by hand without arguments.
set -u
script=$(cd "$(dirname "$0")/../../../tools" && pwd)/publish_release.sh
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work" || exit 1
export GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_SYSTEM=/dev/null
export GIT_AUTHOR_NAME=t GIT_AUTHOR_EMAIL=t GIT_COMMITTER_NAME=t GIT_COMMITTER_EMAIL=t
export GH_REPO=a/b PATH=$work/bin:$PATH
failed=0

mkdir bin
cat > bin/gh <<'GH'
#!/usr/bin/env bash
echo "$*" >> "$(dirname "$0")/../calls"
case "$1 $2" in
    "release list") echo "$LATEST" ;;
    "release delete" | "api -X") exit 1 ;;     # the first nightly has nothing to delete
esac
GH
chmod +x bin/gh

git init -q -b main origin
commit() { echo "set(REWRAITHED_VERSION \"$1\")" > origin/CMakeLists.txt; git -C origin add . && git -C origin commit -q -m "$2"; }
commit 1.0 old; git -C origin tag v1.0
commit 1.1 first
git -C origin commit -q --allow-empty -m second
old=$(git -C origin rev-parse HEAD~1) new=$(git -C origin rev-parse HEAD)

# scenario <name> <channel> <commit> <latest stable> <commit of the nightly> <files> [option]
scenario() {
    name=$1
    rm -rf clone calls
    git -C origin tag -d nightly > /dev/null 2>&1
    [ -z "$5" ] || git -C origin tag nightly "$5"
    git clone -q origin clone
    touch calls
    for file in $6; do install -D /dev/null "clone/files/$file"; done
    said=$(cd clone && CHANNEL=$2 GITHUB_SHA=$3 LATEST=$4 bash "$script" "${@:7}" 2>&1); result=$?
}
check() { [ "$2" = "$3" ] || { echo "FAIL: $name: $1: '$2', not '$3'"; failed=1; }; }

# GitHub's layout: the two files of Windows come in a folder, the others alone
win=release-v1.1/rewraithedv1.1_win32.zip
debug=release-v1.1/rewraithedv1.1_debug-win32.zip
linux=rewraithedv1.1_linux.tar.gz
mac=rewraithedv1.1_macos.dmg
nightly="release/rewraithed_nightly_debug-win32.zip release/rewraithed_nightly_linux.tar.gz"
end="release/rewraithed_nightly_win32.zip --prerelease --target $new --title Nightly ${new:0:7} --notes-file notes.md"
no_mac="::warning::This nightly has no macOS file. GitHub had no Mac, or the build failed there."

scenario "nightly" nightly "$new" v1.0 "$old" "$win $debug $linux $mac"
check result "$result $said" "0 "
check deleted "$(grep -cxE 'release delete nightly --yes|api -X DELETE repos/a/b/git/refs/tags/nightly' calls)" 2
check release "$(tail -1 calls)" "release create nightly $nightly release/rewraithed_nightly_macos.dmg $end"
check notes "$(sed -n '1p;/^- /p' clone/notes.md | tr '\n' ' ')" "Changes since v1.0, newest first: - second - first "

scenario "nightly without a Mac" nightly "$new" v1.0 "" "$win $debug $linux"
check result "$result $said" "0 $no_mac"
check release "$(tail -1 calls)" "release create nightly $nightly $end"

scenario "no stable release yet" nightly "$new" "" "" "$win $debug $linux $mac"
check notes "$(sed -n '1p;/^- /p' clone/notes.md | tr '\n' ' ')" "Changes since the start, newest first: - second - first - old "

scenario "a newer nightly is out" nightly "$old" v1.0 "$new" "$win $debug $linux $mac"
check result "$result $said $(cat calls)" "0 ::notice::A newer nightly is out "

scenario "stable" stable "$new" v1.0 "$old" "$win $debug $linux $mac"
check result "$result $said" "0 "
check release "$(cut -d' ' -f1-10 calls)" "release create v1.1 release/rewraithedv1.1_debug-win32.zip release/$linux release/$mac release/rewraithedv1.1_win32.zip --draft --target $new"

while read -r missing files; do
    scenario "no $missing" nightly "$new" v1.0 "$old" "$files"
    check result "$result $said $(cat calls)" "1 ::error::There is no file rewraithed_nightly$missing "
done <<ROWS
_win32.zip $debug $linux $mac
_debug-win32.zip $win $linux $mac
_linux.tar.gz $win $debug $mac
ROWS

scenario "--check" nightly "$new" v1.0 "$old" "$win $debug $linux" --check
check result "$result $said $(cat calls)" "0  "

[ $failed = 0 ] && echo "publish_release: ok"
exit $failed
