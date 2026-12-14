# 08 Capture (Linshot) [Shared Binary / Budgie labwc Watcher]

Screenshot tool Linshot: `Super+Shift+4` region, `Super+Shift+3` full screen. The `linshot` binary, `linshot*.svg` icons, and desktop entry are shared (bound via `apply-gnome-parity.py` on GNOME and `install.sh` + `aurora-screenshot-binds.service` on Budgie/labwc, gated to Budgie via `ExecCondition`).

## Install

```sh
bash modules/08-capture/install.sh
```

The script copies the Linshot binary, `linshot*.svg` icons, and desktop entry from `$BACKUP_DIR/08-capture/` (adapting `/home/gefaaass/` paths to `$HOME`), then writes the two custom keybindings through Gio (full paths, merging with any existing binds).

Old grim binds for the same keys sit ahead of the Linshot binds in `rc.xml` and shadow them, and `labwc-bridge` rewrites them back from its in-memory tree. The installer therefore also installs `aurora-screenshot-binds.service`, a watcher that strips un-bridged `W-S-3`/`W-S-4` binds after every bridge rewrite and reloads `labwc`.

## Depends on

- Module 01 (bridge syncs custom keybindings into `labwc` `rc.xml`).

## Turn off

Delete the two custom binds (`custom0`/`custom1` in dconf), disable `aurora-screenshot-binds.service`, and remove `~/.local/bin/linshot`.

## Check

- `Super+Shift+4` opens the Linshot region picker. `Super+Shift+3` captures the full screen.
- The action menu in the Linshot desktop entry (region, window, full) works from the app grid search, and its icon renders cleanly.
