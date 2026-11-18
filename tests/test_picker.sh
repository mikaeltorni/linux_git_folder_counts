#!/usr/bin/env bash
set -euo pipefail
build=$(realpath "${1:-build}")
fixture=$(mktemp -d)
trap 'rm -rf "$fixture"' EXIT
git init -q -b master "$fixture/repository"
git -C "$fixture/repository" -c user.name=Fixture -c user.email=fixture@example.invalid commit --allow-empty -qm root
git -C "$fixture/repository" checkout -qb topic
git -C "$fixture/repository" -c user.name=Fixture -c user.email=fixture@example.invalid commit --allow-empty -qm topic
export GTK_MODULES="$build/git-folder-counts-gtk3.so"
export GIT_FOLDER_COUNTS_HELPER="$(dirname "$(realpath "$0")")/../git-folder-counts"
export GSETTINGS_BACKEND=memory NO_AT_BRIDGE=1
xvfb-run -a "$build/test-gtk3-picker" "$fixture"
