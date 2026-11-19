#!/usr/bin/env bash
set -euo pipefail
build=$(realpath "${1:-build}")
fixture=$(mktemp -d)
trap 'rm -rf "$fixture"' EXIT
git init -q -b master "$fixture/repository"
git -C "$fixture/repository" -c user.name=Fixture -c user.email=fixture@example.invalid commit --allow-empty -qm root
git -C "$fixture/repository" checkout -qb topic
git -C "$fixture/repository" -c user.name=Fixture -c user.email=fixture@example.invalid commit --allow-empty -qm topic
gtk3_fixture=$(mktemp -d "$fixture/gtk3.XXXXXX")
mkdir "$gtk3_fixture/plain"
git init -q -b master "$gtk3_fixture/public-zero"
cp -a "$fixture/repository" "$gtk3_fixture/repository"
cp -a "$fixture/repository" "$gtk3_fixture/purple"
git -C "$gtk3_fixture/purple" update-ref refs/remotes/origin/topic HEAD
git init -q -b master "$gtk3_fixture/red"
git -C "$gtk3_fixture/red" -c user.name=Fixture -c user.email=fixture@example.invalid commit --allow-empty -qm root
export GTK_MODULES="$build/git-folder-counts-gtk3.so"
export GFC_TEST_REAL_HELPER="$(dirname "$(realpath "$0")")/../git-folder-counts"
export GIT_FOLDER_COUNTS_HELPER="$fixture/helper"
cat >"$GIT_FOLDER_COUNTS_HELPER" <<'PROBE'
#!/usr/bin/env bash
if [[ $1 == --public ]]; then
    case "${3##*/}" in
        repository|red|public-zero) printf '1\n' ;;
        *) printf '0\n' ;;
    esac
else
    exec "$GFC_TEST_REAL_HELPER" "$@"
fi
PROBE
chmod +x "$GIT_FOLDER_COUNTS_HELPER"
export GSETTINGS_BACKEND=memory NO_AT_BRIDGE=1
xvfb-run -a "$build/test-gtk3-picker" "$gtk3_fixture"
xvfb-run -a env -u GTK_MODULES GIT_FOLDER_COUNTS_TEST_LATE="$build/git-folder-counts-gtk3.so" \
    "$build/test-gtk3-picker" "$gtk3_fixture"
# Exercise the older GTK and GLib bundled by the GitKraken Classic Snap when present.
snap_gtk=/snap/gitkraken/current/usr/lib/x86_64-linux-gnu
snap_core=/snap/core22/current/usr/lib/x86_64-linux-gnu
if [[ -f "$snap_gtk/libgtk-3.so.0" && -x "$snap_core/ld-linux-x86-64.so.2" ]]; then
    xvfb-run -a env GIO_USE_VFS=local "$snap_core/ld-linux-x86-64.so.2" --library-path "$snap_gtk:$snap_core" \
        "$build/test-gtk3-picker" "$gtk3_fixture"
fi
touch "$fixture/ordinary-file"
xvfb-run -a env -u GTK_MODULES GTK_A11Y=none G_DEBUG=fatal-criticals LD_PRELOAD="$build/git-folder-counts-preload.so" "$build/test-gtk4-picker" "$fixture"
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
