# 08 Capture (Linshot)

Screenshot tool Linshot: `Super+Shift+4` region, `Super+Shift+3` full screen.

## Install

```sh
bash modules/08-capture/install.sh
```

The script copies the Linshot binary, `linshot*.svg` icons, and desktop entry from `$BACKUP_DIR/08-capture/` (adapting `/home/gefaaass/` paths to `$HOME`), then writes the two GNOME custom keybindings through Gio.

## Depends on

- Module 00 only.

## Turn off

Delete the two custom binds (`custom0`/`custom1` in `/org/gnome/settings-daemon/plugins/media-keys/custom-keybindings/`) and remove `~/.local/bin/linshot`.

## Check

- `Super+Shift+4` opens the Linshot region picker cleanly.
- `Super+Shift+3` captures the full screen.
- The action menu in the Linshot desktop entry (region, window, full) works from the app menu search, and its icon renders cleanly.
