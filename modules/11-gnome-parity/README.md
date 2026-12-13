# Module 11: GNOME Parity (Budgie Look & Workflow)

Configures GNOME Shell (50/51) for 1:1 visual and workflow parity with the Budgie desktop while keeping Budgie intact as a working fallback session at GDM.

![GNOME 1:1 desktop parity](../../docs/screenshots/gnome-desktop.png)

## What It Configures

- **Single dark bottom taskbar (36 px, no top bar):** via `dash-to-panel@jderose9.github.com`, matching Budgie's `#141414` bottom panel, 3x3 app grid button on the bottom-left, exact 6 pinned apps (`brave-origin-nightly`, `org.gnome.Nautilus`, `org.localsend.localsend_app`, `org.gnome.TextEditor`, `t3code`, `org.gnome.Ptyxis`), AppIndicator tray + Caffeine + 12h clock + battery percentage + quick settings on the bottom-right.
- **Theme, icons, font, cursor, wallpaper:** `Pocillo-dark`, `Gruvbox-Mono`, `Adwaita Sans 11`, `macOS-White`, `prefer-dark`, and `~/.config/background`.
- **Cmd+C / Cmd+V (`aurora-cmd-clipboard@aurorasilicon.org`):** GNOME Shell extension exporting `org.aurora.CmdClipboard` on the session D-Bus and using `Clutter.Seat.create_virtual_device(KEYBOARD_DEVICE)` to send `Ctrl+C`/`Ctrl+V` (or `Ctrl+Shift+C`/`Ctrl+Shift+V` in terminals) when `<Super>c` / `<Super>v` are pressed.
- **Linshot shortcuts:** `<Super><Shift>3` (`linshot full`) and `<Super><Shift>4` (`linshot region`) via GNOME custom media-keys.
- **Budgie fallback isolation:** Budgie-only user services (`aurora-budgie-daemon`, `aurora-repeat-watcher`, `aurora-screenshot-binds`) are gated on `XDG_CURRENT_DESKTOP` matching `Budgie`, and `aurora-brightness-off.py` uses `org.gnome.Mutter.DisplayConfig.PowerSaveMode` under GNOME and `aurora-dpms` under `labwc`.

## Install

```bash
bash modules/11-gnome-parity/install.sh
```
