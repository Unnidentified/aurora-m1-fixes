# Module 11: GNOME Parity (Budgie Look & Workflow)

Configures GNOME Shell (50/51) for 1:1 visual and workflow parity with the Budgie desktop while keeping Budgie intact as a working fallback session at GDM.

![GNOME 1:1 desktop parity](../../docs/screenshots/gnome-desktop.png)

## What It Configures

- **Single dark bottom taskbar (36 px, no top bar):** via `dash-to-panel@jderose9.github.com`, matching Budgie's `#141414` bottom panel, 3x3 app grid button on the bottom-left, 4 fixed sharp joined black workspace squares (`aurora-workspaces@aurorasilicon.org`), exact 6 pinned apps (`brave-origin-nightly`, `org.gnome.Nautilus`, `org.localsend.localsend_app`, `org.gnome.TextEditor`, `t3code` with `StartupWMClass=com.t3tools.T3Code`, `org.gnome.Ptyxis`), AppIndicator tray + Caffeine + 12h clock + battery percentage + quick settings (with the power-profile panel indicator icon hidden by `aurora-panel-tweaks@aurorasilicon.org`) on the bottom-right.
- **Theme, icons, font, cursor, wallpaper:** `Pocillo-dark`, `Gruvbox-Mono`, `Adwaita Sans 11`, `macOS-White`, `prefer-dark`, and `~/.config/background`.
- **Cmd+C / Cmd+V & Control tap switcher:** `aurora-cmd-clipboard@aurorasilicon.org` binds `<Super>c` / `<Super>v` directly via `Main.wm.addKeybinding`, waits for physical `Super` (`MOD4_MASK | SUPER_MASK`) release, and injects `Ctrl+C`/`Ctrl+V` (or `Ctrl+Shift+C`/`Ctrl+Shift+V` in terminals) using `Clutter.VirtualInputDevice.notify_key(...)` evdev keycodes. `org.gnome.mutter overlay-key` is set to `'Control_L'` so tapping `Control` alone opens the GNOME task/app switcher without breaking `Ctrl+C`/`Ctrl+V`.
- **Linshot shortcuts:** `<Super><Shift>3` (`linshot full`) and `<Super><Shift>4` (`linshot region`) via GNOME custom media-keys.
- **Brightness-0 panel off & Budgie isolation:** `aurora-panel-tweaks@aurorasilicon.org` watches `Main.brightnessManager.globalScale` and switches `org.gnome.Mutter.DisplayConfig.PowerSaveMode` off when brightness reaches `0` (even with Auto-Brightness enabled), while `aurora-brightness-off.py` provides the sysfs/DPMS fallback. Budgie-only user services (`aurora-budgie-daemon`, `aurora-repeat-watcher`, `aurora-screenshot-binds`, `aurora-color`) are gated on `XDG_CURRENT_DESKTOP` matching `Budgie`, and Budgie display desktop entries (`org.aurora.Displays`, `org.aurora.NightLight`, `org.buddiesofbudgie.DisplayConfig`) are hidden outside Budgie via `OnlyShowIn=Budgie;`.

## Install

```bash
bash modules/11-gnome-parity/install.sh
```
