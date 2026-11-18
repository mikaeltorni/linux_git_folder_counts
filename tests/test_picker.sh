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
xvfb-run -a env -u GTK_MODULES GIT_FOLDER_COUNTS_TEST_LATE="$build/git-folder-counts-gtk3.so" \
    "$build/test-gtk3-picker" "$fixture"
xvfb-run -a env -u GTK_MODULES GTK_A11Y=none LD_PRELOAD="$build/git-folder-counts-preload.so" "$build/test-gtk4-picker" "$fixture"
git -C "$fixture/repository" update-ref -d refs/remotes/origin/topic
if command -v nautilus >/dev/null && command -v dbus-run-session >/dev/null; then
    for view in list-view icon-view; do
        cell_type=NautilusNameCell
        [[ $view != icon-view ]] || cell_type=NautilusGridCell
        mkdir -p "$fixture/config-$view" "$fixture/cache-$view" "$fixture/runtime-$view"
        chmod 700 "$fixture/runtime-$view"
        XDG_CONFIG_HOME="$fixture/config-$view" XDG_CACHE_HOME="$fixture/cache-$view" \
            XDG_RUNTIME_DIR="$fixture/runtime-$view" GIO_USE_VFS=local \
            xvfb-run -a dbus-run-session -- env -u GSETTINGS_BACKEND -u GTK_MODULES GTK_A11Y=none \
            GIT_FOLDER_COUNTS_TEST_VIEW="$cell_type" bash -c '
                set -e
                gsettings set org.gnome.nautilus.preferences default-folder-viewer "$1"
                exec env LD_PRELOAD="$2:$3" nautilus "$4"
            ' bash "$view" "$build/git-folder-counts-gtk4.so" "$build/test-nautilus.so" "$fixture"
    done
fi
