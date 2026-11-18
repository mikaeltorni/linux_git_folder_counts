#!/usr/bin/env bash
set -euo pipefail
repo=$(dirname "$(dirname "$(realpath "$0")")")
fixture=$(mktemp -d)
trap 'rm -rf "$fixture"' EXIT
export GFC_PREFIX="$fixture/lib" GFC_BIN_DIR="$fixture/bin" GFC_UPDATE_SESSION=0
export XDG_CONFIG_HOME="$fixture/config" XDG_DATA_HOME="$fixture/share" XDG_STATE_HOME="$fixture/state"
export XDG_CACHE_HOME="$fixture/cache"
unset ISC_FUNCTIONS_DIR ISC_COMPONENT_LIB_DIR
export XDG_DATA_DIRS="$fixture/system-share"
export GFC_DESKTOP_PROBE="$fixture/desktop-environment"
mkdir -p "$XDG_DATA_DIRS/applications"
cat >"$fixture/gitkraken-probe" <<'PROBE'
#!/usr/bin/env bash
printf '%s\n' "$GTK_MODULES" "$@" >"$GFC_DESKTOP_PROBE"
PROBE
chmod +x "$fixture/gitkraken-probe"
cat >"$XDG_DATA_DIRS/applications/gitkraken_gitkraken.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=GitKraken Probe
Exec=$fixture/gitkraken-probe %U
DESKTOP
desktop_override="$XDG_DATA_HOME/applications/gitkraken_gitkraken.desktop"
installer=(bash "$repo/install.sh")
[[ $("${installer[@]}" --list-components) == $'git-folder-counts\tGit commit badges in GNOME folder views\ton' ]]
[[ $("${installer[@]}" --detect) == $'git-folder-counts\tabsent' ]]
"${installer[@]}" --export-selection | python3 -m json.tool >/dev/null
if "${installer[@]}" --select git-folder-counts,unknown; then exit 1; fi
if "${installer[@]}" --select git-folder-counts,; then exit 1; fi
if command -v script >/dev/null; then
    printf 'q' | TERM=xterm script -qefc "bash '$repo/install.sh'" /dev/null >"$fixture/menu" || true
    grep -q 'Git commit badges in GNOME folder views' "$fixture/menu"
fi
[[ ! -e $GFC_PREFIX && ! -e $XDG_STATE_HOME ]]
mkdir -p "$XDG_DATA_HOME/dbus-1/services"
user_config="$XDG_DATA_HOME/dbus-1/services/org.gnome.Nautilus.service"
printf '%s\n' 'existing user configuration' > "$user_config"
if "${installer[@]}" --select git-folder-counts; then exit 1; fi
[[ $(cat "$user_config") == 'existing user configuration' ]]
[[ ! -e $GFC_PREFIX ]]
unlink "$user_config"
"${installer[@]}" --select git-folder-counts
[[ $("${installer[@]}" --detect) == $'git-folder-counts\tinstalled' ]]
[[ -x "$GFC_BIN_DIR/with-git-folder-counts" ]]
[[ -f "$desktop_override" ]] || { printf 'Missing desktop entry override\n' >&2; exit 1; }
env -u GTK_MODULES gio launch "$desktop_override" 'file:///tmp/with%20spaces'
for attempt in {1..30}; do
    [[ ! -s $GFC_DESKTOP_PROBE ]] || break
    sleep 0.1
done
grep -Fx "$GFC_PREFIX/git-folder-counts-gtk3.so" "$GFC_DESKTOP_PROBE"
grep -Fx '/tmp/with spaces' "$GFC_DESKTOP_PROBE"
"$GFC_BIN_DIR/with-git-folder-counts" /usr/bin/true
[[ $("$GFC_PREFIX/git-folder-counts" "$fixture") == '0 0' ]]
ln "$GFC_PREFIX/git-folder-counts-gtk3.so" "$fixture/previous-module.so"
"${installer[@]}" --default
[[ ! "$GFC_PREFIX/git-folder-counts-gtk3.so" -ef "$fixture/previous-module.so" ]]
"${installer[@]}" --all
"${installer[@]}" --reconfigure git-folder-counts
"${installer[@]}" --uninstall git-folder-counts
[[ $("${installer[@]}" --detect) == $'git-folder-counts\tabsent' ]]
[[ ! -e "$GFC_BIN_DIR/with-git-folder-counts" ]]
[[ ! -e "$XDG_DATA_HOME/dbus-1/services/org.gnome.Nautilus.service" ]]
[[ ! -e "$desktop_override" ]]
mkdir -p "$(dirname "$desktop_override")"
printf '%s\n' 'existing user launcher' >"$desktop_override"
"${installer[@]}" --select git-folder-counts
"${installer[@]}" --uninstall git-folder-counts
[[ $(cat "$desktop_override") == 'existing user launcher' ]]
printf 'Installer lifecycle passed\n'
