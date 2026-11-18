#!/usr/bin/env python3
"""Add or remove one GTK module while preserving the other GNOME XSettings entries."""

import argparse
import ast
import json
import os
from pathlib import Path
import subprocess
import sys

SCHEMA = "org.gnome.settings-daemon.plugins.xsettings"
KEY = "enabled-gtk-modules"
OVERRIDE = "Gtk/Modules"


def parse_arguments(argv):
    """Parse the action and module path.

    Parameters: argv - raw arguments.
    Returns: action and path.
    """
    print(f"argv={argv!r}", file=sys.stderr)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("add", "remove"))
    parser.add_argument("path")
    args = parser.parse_args(argv)
    result = (args.action, args.path)
    print(result, file=sys.stderr)
    return result


def synchronize_x11_override(action, path):
    """Publish the module to running apps on GNOME versions with startup-only module settings.

    Parameters: action - add or remove; path - managed GTK3 module.
    Returns: None.
    """
    print(f"action={action!r} path={path!r}", file=sys.stderr)
    if not os.environ.get("DISPLAY"):
        print(None, file=sys.stderr)
        return

    import gi
    gi.require_version("Gtk", "3.0")
    from gi.repository import Gio, GLib, Gtk

    settings = Gio.Settings.new(SCHEMA)
    overrides = settings.get_value("overrides")
    entries = {
        child.get_child_value(0).get_string(): child.get_child_value(1).get_variant()
        for child in (overrides.get_child_value(index) for index in range(overrides.n_children()))
    }
    saved = Path(path).with_name(".xsettings-override.json")
    previous = entries.get(OVERRIDE)
    current = previous.get_string() if previous and previous.is_of_type(GLib.VariantType.new("s")) else None
    if action == "add":
        desktop = Gtk.Settings.get_default()
        effective = desktop.get_property("gtk-modules") if desktop else None
        if desktop and (previous is None or current is not None) and path not in (effective or "").split(":"):
            merged = ":".join(item for item in (effective, path) if item)
            if not saved.exists():
                saved.write_text(json.dumps({"previous": current, "managed": merged}), encoding="utf-8")
            entries[OVERRIDE] = GLib.Variant("s", merged)
    elif saved.is_file():
        recorded = json.loads(saved.read_text(encoding="utf-8"))
        if current and path in current.split(":"):
            restored = recorded["previous"] if current == recorded["managed"] else ":".join(
                item for item in current.split(":") if item != path
            )
            if restored is None:
                entries.pop(OVERRIDE, None)
            else:
                entries[OVERRIDE] = GLib.Variant("s", restored)

    value = GLib.Variant("a{sv}", entries)
    if not value.equal(overrides):
        command = ["gsettings", "set", SCHEMA, "overrides", value.print_(True)]
        print(command, file=sys.stderr)
        subprocess.run(command, check=True)
    if action == "remove":
        saved.unlink(missing_ok=True)
    print(None, file=sys.stderr)


def update_modules(action, path):
    """Merge the module into the GNOME XSettings list.

    Parameters: action - add or remove; path - module filename to manage.
    Returns: None.
    """
    print(f"action={action!r} path={path!r}", file=sys.stderr)
    schemas = subprocess.check_output(["gsettings", "list-schemas"], text=True).splitlines()
    if SCHEMA in schemas:
        current = subprocess.check_output(["gsettings", "get", SCHEMA, KEY], text=True).strip()
        modules = ast.literal_eval(current.removeprefix("@as "))
        updated = [module for module in modules if module != path]
        if action == "add":
            updated.append(path)
        if modules != updated:
            command = ["gsettings", "set", SCHEMA, KEY, json.dumps(updated, ensure_ascii=False)]
            print(command, file=sys.stderr)
            subprocess.run(command, check=True)
        synchronize_x11_override(action, path)
    print(None, file=sys.stderr)


if __name__ == "__main__":
    update_modules(*parse_arguments(sys.argv[1:]))
