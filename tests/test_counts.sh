#!/usr/bin/env bash
set -euo pipefail
fixture=$(mktemp -d)
trap 'rm -rf "$fixture"' EXIT
repo="$fixture/repository with spaces"
counts="$(dirname "$(realpath "$0")")/../git-folder-counts"

# Set up a checkout with a known initial branch.
# Parameters: $1 - default branch; $2 - checkout directory.
# Returns: Git's setup status.
make_repo() {
    printf 'branch=%s directory=%s\n' "$1" "$2" >&2
    git init -q -b "$1" "$2"
    git -C "$2" config user.name Fixture
    git -C "$2" config user.email fixture@example.invalid
    printf '0\n' >&2
}

# Compare the public command's two-count output.
# Parameters: $1 - directory; $2 - expected pair.
# Returns: zero when the pair matches.
expect() {
    printf 'directory=%s expected=%s\n' "$1" "$2" >&2
    local actual
    actual=$(python3 "$counts" "$1")
    if [[ "$actual" != "$2" ]]; then
        printf 'Expected %s, got %s for %s\n' "$2" "$actual" "$1" >&2
        return 1
    fi
    printf '0\n' >&2
}

# A legacy master can remain after the remote switches its default to main.
renamed="$fixture/renamed"
make_repo master "$renamed"
git -C "$renamed" commit -qm root --allow-empty
git -C "$renamed" update-ref refs/remotes/origin/master HEAD
git -C "$renamed" checkout -qb main
for step in {1..8}; do
    git -C "$renamed" commit -qm "main $step" --allow-empty
done
git -C "$renamed" update-ref refs/remotes/origin/main HEAD
git -C "$renamed" symbolic-ref refs/remotes/origin/HEAD refs/remotes/origin/main
expect "$renamed" '0 0'
git -C "$renamed" checkout -qb topic
git -C "$renamed" commit -qm topic --allow-empty
expect "$renamed" '1 1'
git -C "$renamed" update-ref refs/remotes/origin/topic HEAD
git -C "$renamed" checkout -q main
expect "$renamed" '0 0'
git -C "$renamed" branch -D topic >/dev/null
git -C "$renamed" reset --hard HEAD~1 >/dev/null
git -C "$renamed" checkout -q --detach refs/remotes/origin/main
expect "$renamed" '0 0'

make_repo master "$repo"
expect "$repo" '0 0'
git -C "$repo" commit -qm root --allow-empty
expect "$repo" '1 0'
git -C "$repo" update-ref refs/remotes/origin/master HEAD
expect "$repo" '0 0'
git -C "$repo" checkout -qb topic
git -C "$repo" commit -qm topic --allow-empty
expect "$repo" '1 1'
git -C "$repo" update-ref refs/remotes/origin/topic HEAD
expect "$repo" '0 1'
git -C "$repo" checkout -q master
expect "$repo" '0 0'
git -C "$repo" branch unpushed-topic topic
git -C "$repo" checkout -q unpushed-topic
git -C "$repo" commit -qm local-topic --allow-empty
expect "$repo" '1 2'
git -C "$repo" checkout -q master
expect "$repo" '0 0'
git -C "$repo" checkout -q --detach
git -C "$repo" commit -qm detached --allow-empty
expect "$repo" '1 1'
git -C "$repo" worktree add -q "$fixture/linked" topic
expect "$fixture/linked" '0 1'
ln -s "$repo" "$fixture/symlink"
expect "$fixture/symlink" '1 1'
mkdir "$repo/ordinary"
expect "$repo/ordinary" '0 0'
expect "$fixture" '0 0'
make_repo main "$fixture/main"
git -C "$fixture/main" commit -qm root --allow-empty
git -C "$fixture/main" checkout -qb feature
git -C "$fixture/main" commit -qm feature --allow-empty
expect "$fixture/main" '2 1'
if python3 "$counts" >/dev/null 2>&1; then
    printf 'Missing argument was accepted\n' >&2
    exit 1
fi
printf 'Git fixture cases passed\n'
