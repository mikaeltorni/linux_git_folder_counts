# Git folder counts

[![Last commit](https://img.shields.io/github/last-commit/mikaeltorni/linux_git_folder_counts)](https://github.com/mikaeltorni/linux_git_folder_counts/commits/master)
[![Commit activity](https://img.shields.io/github/commit-activity/m/mikaeltorni/linux_git_folder_counts)](https://github.com/mikaeltorni/linux_git_folder_counts/graphs/commit-activity)
[![Issues](https://img.shields.io/github/issues/mikaeltorni/linux_git_folder_counts)](https://github.com/mikaeltorni/linux_git_folder_counts/issues)

Show Git commit counts between the folder icon and repository name in GNOME
folder lists. In Files grid view, the counts sit just above the name. A row
can display both counts side by side. Each row reserves space only for the
badges it shows.

| Color | What it counts |
| --- | --- |
| Teal `P` | The repository's GitHub.com `origin` is confirmed public. |
| Red | Commits reachable from the checked-out `HEAD` that are absent from all local remote-tracking refs. |
| Light purple | Commits reachable from the checked-out `HEAD` that are absent from both the local and cached remote tips of the primary branch, when those tips exist. |

The teal `P` appears before the counts, or by itself when both counts are
zero. Visibility uses an anonymous GitHub API request and shares confirmed
results across applications for up to one hour. Commit counts work offline.
Private and unsupported origins leave the `P` hidden. When GitHub is
unreachable, the marker appears only if a fresh cached public result is
available.

The primary branch is read from the locally recorded `origin/HEAD`. Without
that pointer the helper uses `origin/master`, `origin/main`, local `master`,
then local `main`. The numbers follow the checked-out branch or detached commit
of each folder, including linked worktrees.

Zero counts are hidden. With no remote-tracking refs, commits reachable from
the checked-out `HEAD` count as unpushed. With no known primary branch, only the red count is available. The
badges use refs already on disk. Their accuracy after a change on another
machine depends on your last fetch. An open view refreshes after local ref
changes, such as a commit, fetch, or push. Repository roots, linked worktrees,
and bare repositories are supported.

You can check visibility from the command line. The result is `1` for a
confirmed public origin and `0` otherwise.

```bash
./git-folder-counts --public ~/projects/example
```

## Quickstart

Clone the project and see which installer components are available:

```bash
git clone --depth 1 https://github.com/mikaeltorni/linux_git_folder_counts.git
cd linux_git_folder_counts
bash install.sh --list-components
```

## Install

Tested with Ubuntu 24.04, GNOME 46 on X11, GTK 3.24 and GTK 4.14. The owner
installer builds and installs two native GTK integrations in your home
directory. GNOME Files 46 list and grid views are supported.

```bash
sudo apt-get install build-essential pkg-config git python3 python3-gi gir1.2-gtk-3.0 libgtk-3-dev libgtk-4-dev
bash install.sh
```

Use the terminal menu or the programmatic interface. The same component is
available through either entry point.

```bash
bash install.sh --help
bash install.sh --list-components
bash install.sh --select git-folder-counts
bash install.sh --default
bash install.sh --all
bash install.sh --detect
bash install.sh --export-selection
bash install.sh --reconfigure git-folder-counts
bash install.sh --uninstall git-folder-counts
```

The project uses the generated, MIT-licensed
[installer support package](.installer-support/manifest.json). A fresh checkout
can discover and install the component using the bundled support. Set
`ISC_FUNCTIONS_DIR` to test an explicit framework checkout. Package setup above
requires administrator privileges. Standard owner installation and removal run
as your user.

## Use in Apps

The installer registers the GTK 3 module through GNOME XSettings and configures
Files and the installed GTK and GNOME portals for their next activation. The
auxiliary launcher explicitly enables support for applications with direct GTK
choosers. Launch a fresh application process where startup configuration is
needed.

```bash
~/.local/bin/with-git-folder-counts your-gtk-app
```

On systems with a GitKraken desktop entry, the installer enables badges for
new GitKraken processes launched from the normal application icon. Existing
user-created launchers are preserved. Quit GitKraken normally and reopen it
from the icon to apply the change to its repository chooser.

Direct GTK 4 choosers use the launcher. An application that draws its own
chooser, uses a different toolkit, or restricts module loading needs a host
GTK portal for these badges. The rendering hooks follow the GTK and Nautilus
widget layouts described above. New layouts require compatibility checks.

The read-only counter also works independently and prints red then purple.

```bash
./git-folder-counts ~/projects/my-repo
# Example: 2 1
```

## Environment variables

The repository owns the `GFC_*` variables below. The installer reads them from
the environment and, before applying them, prints a notice when a variable
already exists in the current environment, `~/.bashrc`, `~/.profile`,
`~/.zshrc`, `/etc/environment`, or the systemd user environment
(`systemctl --user show-environment`).

| Variable | Meaning | Default | Where it is read/written |
| --- | --- | --- | --- |
| `GFC_PREFIX` | Directory receiving the helper, launcher, and GTK badge modules. | `$HOME/.local/lib/git-folder-counts` (`$TARGET_HOME` under sudo) | `installer/components.sh` |
| `GFC_BIN_DIR` | Directory receiving the `with-git-folder-counts` symlink. | `$HOME/.local/bin` (`$TARGET_HOME` under sudo) | `installer/components.sh` |
| `GFC_UPDATE_SESSION` | `1` applies XSettings/session synchronization in place. | `1` | `installer/components.sh` (`gfc_sync_session`) |
| `GFC_HELPER` | Helper executable the badge modules spawn; overrides the compiled-in path. | compiled-in `HELPER` from the `Makefile` | `src/badges.c` (`g_getenv`), `Makefile`, `tests/test_picker.sh` |
| `GFC_TEST_LATE` | Test-only: GTK 3 module the picker probe loads late. | unset | `tests/gtk3-picker.c`, `tests/test_picker.sh` |
| `GFC_TEST_VIEW` | Test-only: Nautilus cell type the probe expects. | unset | `tests/nautilus-probe.c`, `tests/test_picker.sh` |
| `GFC_DESKTOP_PROBE` | Test-only: file recording the GitKraken launch probe output. | unset | `tests/test_install.sh` |
| `GFC_TEST_REAL_HELPER` | Test-only: real helper the probe delegates to. | unset | `tests/test_picker.sh` |

## Verify

Install `xvfb` and `xauth` for the isolated display tests. Run `make check`
to verify Git states, the actual GTK 3 and GTK 4 chooser widgets, an in-place
ref refresh, XSettings preservation, and clean owner install and removal.
The GTK 4 chooser test revisits a folder and checks that missing symlink
metadata on a file row does not interrupt badge rendering. With Nautilus
installed, the suite also checks both Files views.

[MIT license](LICENSE.md) · [Disclaimer](DISCLAIMER.md)
