#!/usr/bin/env bash
set -euo pipefail
script_path=$(dirname "$(dirname "$(realpath "$0")")")/installer/xsettings.py
fixture=$(mktemp -d)
trap 'rm -rf "$fixture"' EXIT
mkdir "$fixture/config" "$fixture/runtime"
chmod 700 "$fixture/runtime"
XDG_CONFIG_HOME="$fixture/config" XDG_RUNTIME_DIR="$fixture/runtime" \
    xvfb-run -a dbus-run-session -- env -u GSETTINGS_BACKEND GDK_BACKEND=x11 bash -c '
        set -e
        schema=org.gnome.settings-daemon.plugins.xsettings
        gsettings set "$schema" overrides "{\"Net/DoubleClickTime\": <432>}"
        /usr/bin/python3 "$1" add "$2"
        gsettings get "$schema" enabled-gtk-modules | grep -F "$2"
        gsettings get "$schema" overrides | grep -F "Gtk/Modules"
        gsettings get "$schema" overrides | grep -F "Net/DoubleClickTime"
        /usr/bin/python3 "$1" add "$2"
        /usr/bin/python3 "$1" remove "$2"
        if gsettings get "$schema" overrides | grep -F "Gtk/Modules"; then exit 1; fi
        gsettings get "$schema" overrides | grep -F "Net/DoubleClickTime"
        [[ ! -e $(dirname "$2")/.xsettings-override.json ]]
    ' bash "$script_path" "$fixture/module.so"
