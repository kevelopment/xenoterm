#!/usr/bin/env bash
# Brings the changes of a newer Blood release into apps/ and pkg/: tools/sync.sh v0.0.29
# Local changes stay; conflicts are left in the files, as in a merge.
set -euo pipefail
cd "$(dirname "$0")/.."
new="${1:?usage: tools/sync.sh <blood tag>}"
old="$(cat tools/upstream)"
[[ -z "$(git status --porcelain --untracked-files=no)" ]] || { echo "commit your changes first" >&2; exit 1; }
for tag in "$old" "$new"; do
  git fetch -q --no-tags https://github.com/anomalyco/blood "refs/tags/$tag:refs/tags/$tag"
done
# Packages inside a kept folder that are no members themselves, such as pkg/http/h3, are left out.
paths=()
members="$(grep 'members:' workspace.blood | grep -o '"[^"]*"' | tr -d '"')"
while read -r member; do paths+=("$member"); done <<<"$members"
while read -r file; do
  dir="$(dirname "$file")"
  grep -qxF "$dir" <<<"$members" || paths+=(":(exclude)$dir")
done < <(for tag in "$old" "$new"; do git ls-tree -r --name-only "$tag" -- apps/bterm pkg; done | grep '/package\.blood$' | sort -u)
patch="$(mktemp)"
trap 'rm -f "$patch"' EXIT
git diff --binary "$old" "$new" -- "${paths[@]}" >"$patch"
if [[ -s "$patch" ]] && ! git apply --3way "$patch"; then
  [[ -n "$(git status --porcelain --untracked-files=no)" ]] || { echo "nothing was applied" >&2; exit 1; }
  echo "resolve the conflicts above" >&2
fi
echo "$new" >tools/upstream
echo "$old -> $new. If a build misses a package: git checkout $new -- pkg/<name>, then list it in workspace.blood."
