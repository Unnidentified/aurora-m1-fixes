# Module 11: GNOME Desktop Layout and Extensions

Configures GNOME Shell (50/51) with a dark bottom taskbar, compact app menu, sharp workspace squares, instant workspace switching, flicker-free Linshot overlays, and Cmd+C / Cmd+V clipboard mapping. System-wide fixes (hostname, GRUB, Brave, `Gruvbox-Mono` + T3 Code icon, `linshot`) live in `modules/shared/`, `02-appearance`, `08-capture`, and `09-apps`.

![GNOME desktop with dark bottom taskbar](../../docs/screenshots/gnome-desktop.png)

## Depends on

- `modules/shared` (static hostname `aurora` and GRUB auto-hide check)
- `02-appearance` (`Gruvbox-Mono` including `t3code` icon, `Pocillo-dark`, `macOS-White`, wallpaper)
- `08-capture` (`linshot` binary, desktop entry, icons)
- `09-apps` (`brave-origin-nightly`, Flatpaks, LocalSend)

## What It Configures

- **Single dark bottom taskbar (36 px, no top bar):** via `dash-to-panel@jderose9.github.com`, `#141414` bottom panel, compact bottom-left popup menu (`aurora-app-menu@aurorasilicon.org` with search, categories, and user/power footer), 4 fixed wide sharp joined borderless-top/bottom black workspace rectangles (`aurora-workspaces@aurorasilicon.org`), exact 6 pinned apps (`brave-origin-nightly`, `org.gnome.Nautilus`, `org.localsend.localsend_app`, `org.gnome.TextEditor`, `t3code`, `org.gnome.Ptyxis`), evenly spaced AppIndicator tray + Caffeine + 12h clock + battery percentage + quick settings (with the power-profile panel indicator icon hidden by `aurora-panel-tweaks@aurorasilicon.org`) on the bottom-right.
- **Instant workspace switching and flicker-free Linshot:** `aurora-panel-tweaks@aurorasilicon.org` disables GNOME's workspace switch animation (both keybindings and 3-finger swipe settle) so workspace switching and the taskbar squares update immediately, and suppresses GNOME's window map/destroy zoom animation on `linshot` region selection overlays.
- **Theme, icons, font, cursor, wallpaper:** `Pocillo-dark`, `Gruvbox-Mono`, `Adwaita Sans 11`, `macOS-White`, `prefer-dark`, and `~/.config/background`.
- **Cmd+C / Cmd+V and Control tap switcher:** `aurora-cmd-clipboard@aurorasilicon.org` binds `<Super>c` / `<Super>v` directly via `Main.wm.addKeybinding` and injects `Ctrl+C`/`Ctrl+V` (or `Ctrl+Shift+C`/`Ctrl+Shift+V` in terminals) using `Clutter.VirtualInputDevice.notify_key(...)` evdev keycodes. `org.gnome.mutter overlay-key` is set to `'Control_L'` so tapping `Control` alone opens the switcher without breaking `Ctrl+C`/`Ctrl+V`.
- **Linshot shortcuts:** `<Super><Shift>3` (`linshot full`) and `<Super><Shift>4` (`linshot region`) via GNOME custom media-keys.
- **Brightness-0 panel off:** `aurora-panel-tweaks@aurorasilicon.org` watches `Main.brightnessManager.globalScale` and switches `org.gnome.Mutter.DisplayConfig.PowerSaveMode` off when brightness reaches `0` (even with Auto-Brightness enabled), while `aurora-brightness-off.py` provides the sysfs watcher.

## Install

```bash
bash modules/11-gnome-parity/install.sh
```
