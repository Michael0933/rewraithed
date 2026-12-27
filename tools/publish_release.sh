#!/usr/bin/env bash
# Publishes the files that GitHub built for all systems. Called from the job "publish" of
# .github/workflows/release.yml, and with --check from the job "Release files" of build.yml.
#   tools/publish_release.sh              CHANNEL=nightly replaces the nightly, stable makes a draft
#   tools/publish_release.sh --check      only looks if all files are there
# It takes the files from files/ and puts them in release/ with their public names.
# It reads CHANNEL, GH_TOKEN, GH_REPO and GITHUB_SHA.
set -euo pipefail

version=$(sed -n 's/^set(REWRAITHED_VERSION "\(.*\)")$/\1/p' CMakeLists.txt)
name=rewraithedv$version
[ "$CHANNEL" = stable ] || name=rewraithed_nightly

# An artifact with more than one file keeps its folders, so the files are at different depths
mkdir release
while IFS= read -r file; do
    base=${file##*/}
    mv "$file" "release/${base/rewraithedv$version/$name}"
done < <(find files -type f)

# The launcher finds its file by these ends. Without one of them, the old nightly must stay.
for end in _win32.zip _debug-win32.zip _linux.tar.gz; do
    [ -f "release/$name$end" ] || { echo "::error::There is no file $name$end"; exit 1; }
done
[ "${1:-}" != --check ] || exit 0

if [ "$CHANNEL" = stable ]; then
    gh release create "v$version" release/* --draft --target "$GITHUB_SHA" --title "Rewraithed - $version" \
        --notes "Write the notes, then press Publish. The launchers see the release only after that."
    exit
fi

[ -f "release/${name}_macos.dmg" ] ||
    echo "::warning::This nightly has no macOS file. GitHub had no Mac, or the build failed there."
last=$(git rev-parse -q --verify 'refs/tags/nightly^{commit}' || true)
if [ -n "$last" ] && [ "$last" != "$GITHUB_SHA" ] && git merge-base --is-ancestor "$GITHUB_SHA" "$last"; then
    echo "::notice::A newer nightly is out"
    exit
fi
# The launcher shows these notes as plain text
stable=$(gh release list --json tagName,isLatest --jq '.[] | select(.isLatest).tagName')
{
    echo "Changes since ${stable:-the start}, newest first:"
    echo
    git log --no-merges -50 --format='- %s' "${stable:+$stable..}$GITHUB_SHA"
    echo
    echo "A nightly is the newest state of the game. It can have faults that a stable release does not have."
} > notes.md
# A new release takes its commit from an old tag, so the tag goes too
gh release delete nightly --yes || true
gh api -X DELETE "repos/$GH_REPO/git/refs/tags/nightly" || true
gh release create nightly release/* --prerelease --target "$GITHUB_SHA" \
    --title "Nightly ${GITHUB_SHA:0:7}" --notes-file notes.md
