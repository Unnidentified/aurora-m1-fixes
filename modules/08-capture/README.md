# 08 Capture (Linshot)

Screenshot tool Linshot: Super+Shift+3 full screen, Super+Shift+4 region.

## Install

```sh
bash modules/08-capture/install.sh
```

The script copies the Linshot binary and desktop entry from the backup zip folder `08-capture/` (the binary is not built from source here; it is the exact build from the original machine), then writes the two custom keybindings through Gio (full paths, merging with any existing binds). The old grim binds must not exist on a fresh install: only the Linshot binds are written, so Super+Shift+3/4 start Linshot, not grim+slurp.

Save location and clipboard behavior are Linshot settings inside the binary defaults on this machine (no config files needed beyond the binds).

Old grim binds for the same keys sit ahead of the Linshot binds in rc.xml and shadow them, and the bridge rewrites them back from its in-memory tree. The installer therefore also installs `aurora-screenshot-binds`, a watcher service that strips grim binds after every bridge rewrite (same pattern as the swipe binds). On a fresh install there are no grim binds to strip; the watcher stays as a guard.

## Depends on

- Module 01 (bridge syncs custom keybindings into labwc rc.xml).

## Turn off

Delete the two custom binds (custom0/custom1 in dconf) and `~/.local/bin/linshot`.

## Check

- Super+Shift+4 opens the Linshot region picker. Super+Shift+3 captures the full screen.
- The action menu in the Linshot desktop entry (region, window, full) works from the app grid search.
