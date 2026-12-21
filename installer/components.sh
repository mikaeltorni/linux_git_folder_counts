#!/usr/bin/env bash

# Print a notice when an owned environment variable already exists in the
# user's system (current environment, shell rc files, /etc/environment, or the
# systemd user environment), so an inherited value is visible before it is used.
# Must run before the GFC_* defaults below are applied.
# Parameters: variable names. Returns: none.
gfc_notice_existing_env() {
    printf 'parameters=%s\n' "$*" >&2
    local name home path line
    home=${TARGET_HOME:-$HOME}
    for name in "$@"; do
        if [[ -n ${!name:-} ]]; then
            printf 'Notice: %s already exists in the current environment (%s=%s) - the installer will use this value\n' "$name" "$name" "${!name}" >&2
            continue
        fi
        for path in "$home/.bashrc" "$home/.profile" "$home/.zshrc" /etc/environment; do
            if [[ -r $path ]]; then
                line=$(grep -E "(^|[[:space:];])export[[:space:]]+$name=|^$name=" "$path" 2>/dev/null | tail -n 1) || line=
                if [[ -n $line ]]; then
                    printf 'Notice: %s already exists in %s (%s) - the installer will keep it unless the current environment overrides it\n' "$name" "$path" "$line" >&2
                    break
                fi
            fi
        done
        if command -v systemctl >/dev/null 2>&1; then
            line=$(systemctl --user show-environment 2>/dev/null | grep "^$name=" | tail -n 1) || line=
            if [[ -n $line ]]; then
                printf 'Notice: %s already exists in the systemd user environment (%s) - the installer will keep it unless the current environment overrides it\n' "$name" "$line" >&2
            fi
        fi
    done
    printf '0\n' >&2
}

gfc_notice_existing_env GFC_PREFIX GFC_BIN_DIR GFC_UPDATE_SESSION GFC_HELPER

GFC_PREFIX=${GFC_PREFIX:-${TARGET_HOME:-$HOME}/.local/lib/git-folder-counts}
GFC_BIN_DIR=${GFC_BIN_DIR:-${TARGET_HOME:-$HOME}/.local/bin}
GFC_CONFIG=${XDG_CONFIG_HOME:-${TARGET_HOME:-$HOME}/.config}
GFC_DATA=${XDG_DATA_HOME:-${TARGET_HOME:-$HOME}/.local/share}
GFC_PORTAL_DIR="$GFC_CONFIG/systemd/user/xdg-desktop-portal-gnome.service.d"
GFC_GTK_PORTAL_DIR="$GFC_CONFIG/systemd/user/xdg-desktop-portal-gtk.service.d"
GFC_NAUTILUS_SERVICE="$GFC_DATA/dbus-1/services/org.gnome.Nautilus.service"
GFC_MARKER='# Managed by linux_git_folder_counts'
GFC_GITKRAKEN_ENTRIES=(gitkraken_gitkraken.desktop gitkraken.desktop)

# Ensure a managed path is available without overwriting existing user configuration.
# Parameters: $1 - proposed destination. Returns: zero when free or owned.
gfc_require_owned_or_absent() {
    printf 'destination=%s\n' "$1" >&2
    if [[ -L "$1" ]] || { [[ -e "$1" ]] && ! grep -Fxq "$GFC_MARKER" "$1"; }; then
        printf 'Existing configuration must be preserved at %s\n1\n' "$1" >&2
        return 1
    fi
    printf '0\n' >&2
}

# Install one marked session configuration file, supplied on stdin.
# Parameters: $1 - destination path. Returns: zero after installation.
gfc_install_config() {
    printf 'destination=%s\n' "$1" >&2
    local path=$1 staged
    gfc_require_owned_or_absent "$path" || return
    mkdir -p "$(dirname "$path")" || return
    staged=$(mktemp "${path}.XXXXXX") || return
    { printf '%s\n' "$GFC_MARKER"; cat; } > "$staged" || return
    chmod 644 "$staged" && mv -Tf -- "$staged" "$path" || return
    printf '0\n' >&2
}

# Enable badges for new GitKraken processes launched from the desktop.
# Parameters: none. Returns: zero after installing available launchers.
gfc_install_gitkraken_launchers() {
    printf 'parameters=none\n' >&2
    local -a data_dirs
    IFS=: read -ra data_dirs <<< "${XDG_DATA_DIRS:-/usr/local/share:/usr/share:/var/lib/snapd/desktop}"
    local id directory original destination
    for id in "${GFC_GITKRAKEN_ENTRIES[@]}"; do
        destination="$GFC_DATA/applications/$id"
        gfc_require_owned_or_absent "$destination" || continue
        for directory in "${data_dirs[@]}"; do
            [[ $directory == /* ]] || continue
            original="$directory/applications/$id"
            [[ -r "$original" ]] || continue
            awk -v launcher="$GFC_PREFIX/with-git-folder-counts" '
                /^Exec=/ { sub(/^Exec=/, "Exec=\"" launcher "\" ") }
                /^DBusActivatable=true$/ { $0 = "DBusActivatable=false" }
                { print }
            ' "$original" | gfc_install_config "$destination" || return
            break
        done
    done
    printf '0\n' >&2
}

# Apply only changes that the current user session can read in place.
# Parameters: $1 - add/remove. Returns: zero after session synchronization or offline setup.
gfc_sync_session() {
    printf 'action=%s\n' "$1" >&2
    if [[ ${GFC_UPDATE_SESSION:-1} == 1 ]]; then
        local settings=(/usr/bin/python3 "$SCRIPT_DIR/installer/xsettings.py" "$1" "$GFC_PREFIX/git-folder-counts-gtk3.so")
        if [[ -n ${DBUS_SESSION_BUS_ADDRESS:-} ]]; then
            GDK_BACKEND=x11 "${settings[@]}" || return
            if systemctl --user show-environment >/dev/null 2>&1; then
                printf 'systemctl --user daemon-reload\n' >&2
                systemctl --user daemon-reload || return
            fi
        elif command -v dbus-run-session >/dev/null; then
            dbus-run-session -- env -u DISPLAY "${settings[@]}" || return
        fi
    fi
    printf '0\n' >&2
}

# Install the badge modules and the user-owned GNOME integration files.
# Parameters: none. Returns: zero after successful installation.
gfc_install() {
    printf 'parameters=none\n' >&2
    local packages=(build-essential pkg-config git python3 python3-gi gir1.2-gtk-3.0 libgtk-3-dev libgtk-4-dev)
    if (( EUID == 0 )); then
        if [[ -z ${TARGET_USER:-} ]]; then
            printf 'Run the installer from the desktop user account.\n1\n' >&2
            return 1
        fi
        if ! pkg-config --exists 'gtk+-3.0 >= 3.24' 'gtk4 >= 4.14'; then
            DEBIAN_FRONTEND=noninteractive apt-get install -y "${packages[@]}" || return
        fi
        local status=0
        run_as_target bash "$SCRIPT_DIR/install.sh" --select git-folder-counts || status=$?
        printf '%d\n' "$status" >&2
        return "$status"
    fi
    if [[ -z ${GTK3_CFLAGS:-} || -z ${GTK4_CFLAGS:-} ]]; then
        if ! command -v make >/dev/null || ! command -v pkg-config >/dev/null ||
            ! pkg-config --exists 'gtk+-3.0 >= 3.24' 'gtk4 >= 4.14'; then
            printf 'Install the GTK build dependencies, then run the installer again.\n  sudo apt-get install %s\n1\n' "${packages[*]}" >&2
            return 1
        fi
    fi
    if [[ $GFC_PREFIX != /* || $GFC_PREFIX =~ [[:space:]:%\"\\] ]]; then
        printf 'The module directory must be absolute and usable by the GTK and ELF loaders: %s\n1\n' "$GFC_PREFIX" >&2
        return 1
    fi
    local path launcher="$GFC_BIN_DIR/with-git-folder-counts"
    for path in "$GFC_PORTAL_DIR/git-folder-counts.conf" "$GFC_GTK_PORTAL_DIR/git-folder-counts.conf" "$GFC_NAUTILUS_SERVICE"; do
        gfc_require_owned_or_absent "$path" || return
    done
    if [[ -e "$launcher" || -L "$launcher" ]] &&
        [[ ! -L "$launcher" || $(readlink "$launcher") != "$GFC_PREFIX/with-git-folder-counts" ]]; then
        printf 'Existing launcher must be preserved at %s\n1\n' "$launcher" >&2
        return 1
    fi
    mkdir -p "$GFC_PREFIX" "$GFC_BIN_DIR" || return
    local build
    build=$(mktemp -d "$GFC_PREFIX/.build.XXXXXX") || return
    local payload=(git-folder-counts with-git-folder-counts git-folder-counts-gtk3.so git-folder-counts-gtk4.so git-folder-counts-preload.so)
    local result=0
    if make -s -C "$SCRIPT_DIR" BUILD_DIR="$build" HELPER="$GFC_PREFIX/git-folder-counts" CPPFLAGS=-DGIT_FOLDER_COUNTS_QUIET &&
       chmod 644 "$build/"*.so &&
       install -m 755 "$SCRIPT_DIR/git-folder-counts" "$SCRIPT_DIR/installer/with-git-folder-counts" "$build/"; then
        for path in "${payload[@]}"; do
            # A different inode keeps existing applications' memory maps valid.
            mv -Tf -- "$build/$path" "$GFC_PREFIX/$path" || { result=1; break; }
        done
    else
        result=1
    fi
    for path in "${payload[@]}"; do
        [[ ! -e "$build/$path" ]] || unlink "$build/$path"
    done
    rmdir -- "$build"
    if (( result != 0 )); then
        printf '%d\n' "$result" >&2
        return "$result"
    fi
    ln -sfn -- "$GFC_PREFIX/with-git-folder-counts" "$launcher" || return
    if [[ -x /usr/bin/nautilus ]]; then
        gfc_install_config "$GFC_NAUTILUS_SERVICE" <<EOF_NAUTILUS || return
[D-BUS Service]
Name=org.gnome.Nautilus
Exec=$GFC_PREFIX/with-git-folder-counts /usr/bin/nautilus --gapplication-service
EOF_NAUTILUS
    fi
    if [[ -x /usr/libexec/xdg-desktop-portal-gnome ]]; then
        gfc_install_config "$GFC_PORTAL_DIR/git-folder-counts.conf" <<EOF_PORTAL || return
[Service]
ExecStart=
ExecStart=$GFC_PREFIX/with-git-folder-counts /usr/libexec/xdg-desktop-portal-gnome
EOF_PORTAL
    fi
    if [[ -x /usr/libexec/xdg-desktop-portal-gtk ]]; then
        gfc_install_config "$GFC_GTK_PORTAL_DIR/git-folder-counts.conf" <<EOF_PORTAL || return
[Service]
ExecStart=
ExecStart=$GFC_PREFIX/with-git-folder-counts /usr/libexec/xdg-desktop-portal-gtk
EOF_PORTAL
    fi
    gfc_install_gitkraken_launchers || return
    gfc_sync_session add || return
    printf '0\n' >&2
}

# Detect the installed application files.
# Parameters: none. Returns: zero when the launcher and both GTK modules exist.
gfc_detect() {
    printf 'parameters=none\n' >&2
    local status=1
    if [[ -x "$GFC_PREFIX/git-folder-counts" && -x "$GFC_BIN_DIR/with-git-folder-counts" &&
          -f "$GFC_PREFIX/git-folder-counts-gtk3.so" && -f "$GFC_PREFIX/git-folder-counts-gtk4.so" &&
          -f "$GFC_PREFIX/git-folder-counts-preload.so" ]]; then
        status=0
    fi
    printf '%d\n' "$status" >&2
    return "$status"
}

# Remove only the files managed by this installer.
# Parameters: none. Returns: zero after removal.
gfc_uninstall() {
    printf 'parameters=none\n' >&2
    if (( EUID == 0 )); then
        if [[ -z ${TARGET_USER:-} ]]; then
            printf 'Run the installer from the desktop user account.\n1\n' >&2
            return 1
        fi
        local status=0
        run_as_target bash "$SCRIPT_DIR/install.sh" --uninstall git-folder-counts || status=$?
        printf '%d\n' "$status" >&2
        return "$status"
    fi
    local path id launcher="$GFC_BIN_DIR/with-git-folder-counts"
    local -a managed=("$GFC_PORTAL_DIR/git-folder-counts.conf" "$GFC_GTK_PORTAL_DIR/git-folder-counts.conf" "$GFC_NAUTILUS_SERVICE")
    for id in "${GFC_GITKRAKEN_ENTRIES[@]}"; do
        managed+=("$GFC_DATA/applications/$id")
    done
    for path in "${managed[@]}"; do
        if [[ -f "$path" && ! -L "$path" ]] && grep -Fxq "$GFC_MARKER" "$path"; then
            unlink "$path" || return
        fi
    done
    gfc_sync_session remove || return
    if [[ -L "$launcher" && $(readlink "$launcher") == "$GFC_PREFIX/with-git-folder-counts" ]]; then
        unlink "$launcher" || return
    fi
    rm -f -- "$GFC_PREFIX/"{git-folder-counts,with-git-folder-counts,git-folder-counts-gtk3.so,git-folder-counts-gtk4.so,git-folder-counts-preload.so} || return
    rmdir -- "$GFC_PREFIX" 2>/dev/null || true
    printf '0\n' >&2
}

ISC_COMPONENTS=(
    'git-folder-counts|Git commit badges in GNOME folder views|on|gfc_install|gfc_detect|gfc_uninstall'
)
