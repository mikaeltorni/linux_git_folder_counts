#!/usr/bin/env python3
"""Add or remove one GTK module while preserving the other GNOME XSettings entries."""

import argparse
import ast
import json
import subprocess
import sys

SCHEMA = "org.gnome.settings-daemon.plugins.xsettings"
KEY = "enabled-gtk-modules"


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
    print(None, file=sys.stderr)


if __name__ == "__main__":
    update_modules(*parse_arguments(sys.argv[1:]))
