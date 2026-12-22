#!/usr/bin/env bash
# Run in a disposable Actions checkout. Keep the cache tree out of master.
set -euo pipefail
branch=refs/heads/windows-build-cache
cache=build/windows/.sccache
parent=()
if git ls-remote --exit-code origin "$branch" >/dev/null; then
    git fetch --depth=1 --no-tags origin "$branch"
    parent=(-p "$(git rev-parse FETCH_HEAD)")
elif [[ $? != 2 ]]; then
    echo 'Unable to query the Windows cache branch.' >&2
    exit 1
fi

case "${1:-}" in
    restore)
        if (( ! ${#parent[@]} )); then
            echo 'No repository cache yet.'
            exit 0
        fi
        mkdir -p "$cache"
        git archive FETCH_HEAD | tar -xf - -C "$cache"
        echo "Restored $(git ls-tree -r --name-only FETCH_HEAD | wc -l) compiler cache entries."
        ;;
    save)
        # Use an isolated index so neither the checkout nor its staging area changes.
        export GIT_INDEX_FILE="$(git rev-parse --absolute-git-dir)/windows-cache-index"
        git read-tree --empty
        git -c core.autocrlf=false add --sparse -f -- "$cache"
        tree=$(git write-tree --prefix="$cache/")
        count=$(git ls-tree -r --name-only "$tree" | wc -l)
        if (( count == 0 )); then echo 'Empty compiler cache.' >&2; exit 1; fi
        if (( ${#parent[@]} )) && [[ $tree == "$(git rev-parse 'FETCH_HEAD^{tree}')" ]]; then
            echo "All $count cache entries are current."
            exit 0
        fi
        commit=$(git -c user.name='github-actions[bot]' -c user.email='41898282+github-actions[bot]@users.noreply.github.com' \
            commit-tree "$tree" "${parent[@]}" -m "Refresh $count Windows x64 compiler cache entries from $GITHUB_SHA")
        git push origin "$commit:$branch"
        ;;
    *) echo "Usage: $0 restore|save" >&2; exit 2 ;;
esac
