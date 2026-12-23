# Git Folder Counts development guide

Developer notes for [Git Folder Counts](../README.md). See also the [counting and installer reference](configuration.md).

## Run the tests

Install `xvfb` and `xauth`, which provide a separate virtual display, then run:

```bash
make check
```

The suite covers:

- Git states and public repository checks
- real GTK 3 and GTK 4 file picker widgets, including a refresh after refs change
- a GTK 4 row with missing symlink data, which must not interrupt badge drawing
- XSettings values being preserved
- a clean installation and removal
- both GNOME Files views, when Nautilus is installed

## Code layout

| Path | Responsibility |
| --- | --- |
| `git-folder-counts` | Counts commits and checks public status |
| `src/badges.c` | Shared badge logic |
| `src/gtk3.c`, `src/gtk4.c` | Badge drawing for each GTK version |
| `src/preload.c` | Library preloaded into started apps |
| `installer/components.sh` | Build, installation and removal |
| `installer/xsettings.py` | GTK module registration |
| `installer/with-git-folder-counts` | App launcher |

`.installer-support/` is a bundled, MIT-licensed copy of the shared installer framework; its [manifest](../.installer-support/manifest.json) records where it came from. Set `ISC_FUNCTIONS_DIR` to test another copy.

## Test variables

| Variable | What it does |
| --- | --- |
| `GFC_TEST_LATE` | GTK 3 module that the file picker test loads late |
| `GFC_TEST_VIEW` | GNOME Files cell type that the test expects |
| `GFC_DESKTOP_PROBE` | File that records the GitKraken launch test |
| `GFC_TEST_REAL_HELPER` | Real helper that the test helper calls |

All are unset by default.
