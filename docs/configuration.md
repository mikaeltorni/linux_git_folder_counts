# Git Folder Counts reference

Details for [Git Folder Counts](../README.md): counting rules, app support and installer commands.

## How commits are counted

- **Red:** commits reachable from the checked-out `HEAD` that are absent from every local remote-tracking ref, Git's stored copy of the remote branches. With no such refs, every commit reachable from `HEAD` counts.
- **Purple:** commits reachable from `HEAD` that are absent from both the local and the last fetched tip of the main branch, where those exist.

The main branch comes from the locally stored `origin/HEAD`. Without it, the tool tries `origin/master`, `origin/main`, local `master`, then local `main`. If none exists, only the red count is available.

Numbers follow the branch or detached commit checked out in each folder, including linked worktrees.

## Public repository badge

The check sends an anonymous request to the GitHub API. Results are shared between apps for up to one hour and stored in `${XDG_CACHE_HOME:-~/.cache}/git-folder-counts`. When GitHub cannot be reached, the badge appears only if a recent public result is stored.

`P` appears before the counts, or alone when both are zero.

## How the badges reach each app

| App | How it works |
| --- | --- |
| GNOME Files | Started with the badge modules by a user service file |
| Apps using the GNOME or GTK file picker portal | The portal, a shared system file picker, is started with the modules |
| GTK 3 apps with their own picker | The module is registered through GNOME's XSettings; needs a new app process |
| GTK 4 apps with their own picker | Start them with `with-git-folder-counts` |
| GitKraken | A desktop entry in your home folder starts it with the launcher; it is made only when GitKraken is installed |

Launchers you created yourself are kept. The installer stops rather than replace a configuration file it does not manage.

Badge drawing depends on the row layouts of GTK 3.24, GTK 4.14 and GNOME Files 46. Other layouts need a compatibility check.

## Installer commands

| Command | Behavior |
| --- | --- |
| `bash install.sh` | Open the menu in a terminal; otherwise use the default selection |
| `bash install.sh --help` | Show usage |
| `bash install.sh --list-components` | List components |
| `bash install.sh --default` | Install the default component |
| `bash install.sh --all` | Install every component |
| `bash install.sh --select git-folder-counts` | Install this component |
| `bash install.sh --reconfigure git-folder-counts` | Build and apply it again |
| `bash install.sh --uninstall git-folder-counts` | Remove it |
| `bash install.sh --detect` | Show whether it is installed |
| `bash install.sh --export-selection` | Print the selection as JSON without applying it |
| `bash install.sh --config NAME` | Load a named or JSON selection |
| `bash install.sh --auth` | Allow actions that need authentication |
| `bash install.sh --configure-component ID` | Open a component's settings screen |
| `bash install.sh --list-configurable-components` | List components with settings screens |
| `bash install.sh --list-select-configure-components` | List components configured on selection |
| `bash install.sh --list-component-config-values` | List editable settings |

This component has no settings screen.

The installer prints a notice when `GFC_PREFIX`, `GFC_BIN_DIR`, `GFC_UPDATE_SESSION` or `GFC_HELPER` is already set in the current environment, `~/.bashrc`, `~/.profile`, `~/.zshrc`, `/etc/environment` or the systemd user environment.

`GFC_PREFIX` must be an absolute path without spaces, colons, percent signs, double quotes or backslashes. `XDG_CONFIG_HOME` and `XDG_DATA_HOME` move the service files and desktop entries.
