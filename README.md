# Git folder counts

This repository is part of [Mt_stack](https://github.com/mikaeltorni/mt_stack), a collection of independent Linux setup projects.

Git Folder Counts shows unpushed and off-default-branch Git commits and marks public GitHub repositories with folder badges in GNOME Files.

You see which projects still need a push while browsing folders, without opening a terminal. The same badges appear in many "Open" and "Save" file pickers. It is for developers who keep several Git repositories on a GNOME desktop.

[![Last commit](https://img.shields.io/github/last-commit/mikaeltorni/linux_git_folder_counts)](https://github.com/mikaeltorni/linux_git_folder_counts/commits/master)
[![Commit activity](https://img.shields.io/github/commit-activity/m/mikaeltorni/linux_git_folder_counts)](https://github.com/mikaeltorni/linux_git_folder_counts/graphs/commit-activity)
[![Issues](https://img.shields.io/github/issues/mikaeltorni/linux_git_folder_counts)](https://github.com/mikaeltorni/linux_git_folder_counts/issues)

[Badges](#git-commit-badges-in-gnome-files) · [Requirements](#requirements-for-git-folder-counts) · [Install](#install) · [Usage](#use-in-apps) · [Configuration](#configuration-and-environment-variables) · [FAQ](#frequently-asked-questions)

## Git commit badges in GNOME Files

| Badge | What it means |
| --- | --- |
| Teal `P` | The repository's `origin` is a public GitHub.com repository |
| Red number | Commits on the current checkout that are not on any remote branch you have fetched |
| Light purple number | Commits on the current checkout that are not on the main branch, locally or as last fetched |

- Badges sit between the folder icon and the name in lists, and just above the name in grid view.
- Zero counts are hidden, and rows without badges use no extra space.
- Open windows refresh after a local commit, fetch or push.
- Normal repositories, linked worktrees and bare repositories all work.
- Commit counts work offline. Your repositories are only read, never changed.

It is a set of folder badges, not a Git client: it does not fetch, push or show uncommitted files.

## Requirements for Git Folder Counts

| Need | Details |
| --- | --- |
| Operating system | Tested on Ubuntu 24.04 with GNOME 46 on X11 |
| File manager | GNOME Files (Nautilus) 46, in list or grid view |
| Toolkits | GTK 3.24 and GTK 4.14 or newer; GTK is the library GNOME apps use to draw windows |
| Build packages | Installed by the first command below |
| Internet | Only for the public `P` badge |

Other GNOME versions may arrange folder rows differently and have not been tested.

## Install

```bash
sudo apt-get install build-essential pkg-config git python3 python3-gi gir1.2-gtk-3.0 libgtk-3-dev libgtk-4-dev
git clone https://github.com/mikaeltorni/linux_git_folder_counts.git
cd linux_git_folder_counts
bash install.sh
```

Only the package command needs `sudo`; run the installer as your normal user. It builds the badge modules and installs them in your home folder. A menu opens in a terminal, with one component, `git-folder-counts`, on by default. To skip the menu, run `bash install.sh --default`.

Quit GNOME Files and open it again to see the badges. Log out and back in once so that the shared system file picker loads them too. This project has its own installer and is not in the Mt_stack menu.

### Verify, update and uninstall

```bash
bash install.sh --detect                          # installed or absent
./git-folder-counts ~/projects/my-repo            # prints the red, then the purple count
git pull && bash install.sh --reconfigure git-folder-counts
bash install.sh --uninstall git-folder-counts
```

All flags are in the [installer reference](docs/configuration.md#installer-commands).

## Use in Apps

GNOME Files and standard file pickers need no further steps once restarted. For an app that does not show badges in its file picker, start it through the launcher:

```bash
~/.local/bin/with-git-folder-counts your-gtk-app
```

If GitKraken is installed, its normal icon starts it with badges. Quit and reopen it once. App support is described in [how the badges reach each app](docs/configuration.md#how-the-badges-reach-each-app).

### Check a repository from the command line

```bash
./git-folder-counts ~/projects/example            # for example: 2 1
./git-folder-counts --public ~/projects/example   # 1 if confirmed public, otherwise 0
```

Add `2>/dev/null` to hide the diagnostic lines.

## Configuration and environment variables

No configuration is needed. These optional variables are read by the installer, except where noted.

| Variable | Default | What it does |
| --- | --- | --- |
| `GFC_PREFIX` | `~/.local/lib/git-folder-counts` | Folder for the badge modules |
| `GFC_BIN_DIR` | `~/.local/bin` | Folder for the `with-git-folder-counts` launcher |
| `GFC_UPDATE_SESSION` | `1` | Set to another value to leave the current desktop session unchanged |
| `GFC_HELPER` | the installed helper | Read by apps: another counting program to run |

If you change `GFC_PREFIX` or `GFC_BIN_DIR`, use the same values when you uninstall. Test-only variables are in the [development guide](docs/development.md#test-variables).

## Frequently asked questions

### Why is the Git commit count out of date?

The counts use what your last `git fetch` stored on disk. If someone pushed from another computer, run `git fetch` in that repository. The open window then refreshes.

### Why is the purple number missing?

It is hidden at zero. It is also missing when no main branch is known; the tool looks for the remote's default branch, then `master` or `main`. See [how commits are counted](docs/configuration.md#how-commits-are-counted).

### Does Git Folder Counts send data to GitHub?

Yes, for the `P` badge only. It asks GitHub's public API about the owner and name of a GitHub.com `origin`, without logging in, and keeps the answer for up to an hour. Commit counts never use the network.

### Why does a public repository not show the P badge?

The badge appears only after GitHub confirms that the repository is public. It stays hidden for private repositories, other hosting sites, and when GitHub cannot be reached and no recent answer is stored.

### Why does an app not show folder badges?

Quit the app fully and start it again. If that fails, use the launcher above. Apps that draw their own file picker, use another toolkit or block extra modules cannot show the badges.

## Related projects

- [Mt_stack](https://github.com/mikaeltorni/mt_stack) lists related Linux setup projects.
- [Linux Configuration Setup](https://github.com/mikaeltorni/linux_configuration_setup) configures the GNOME desktop, Kitty and tmux.
- [Linux Programming Setup](https://github.com/mikaeltorni/linux_programming_setup) installs editors and development tools.

## Development and license

See the [development guide](docs/development.md) for tests. Released under the [MIT License](LICENSE.md) without warranty; read the [disclaimer](DISCLAIMER.md) before relying on it.
