# 02 Appearance [Shared — GNOME & Budgie]

Dark Pocillo theme, Gruvbox-Mono icons (synced to menu artwork plus the T3 Code Gruvbox-Mono icon), macOS cursors, wallpaper, and GDM look.

## Install

Run `bash modules/02-appearance/install.sh` (asks for sudo to configure GDM dconf). It handles all steps:

1. Apply the gsettings fragment (`Gruvbox-Mono` icons, `Pocillo-dark` GTK theme, `macOS-White` cursor, `Adwaita Sans 11` font, text scaling `1.0`; note `1.046` was the optional 9%-smaller-than-native experiment).
2. Copy `Gruvbox-Mono/` from `$BACKUP_DIR/02-appearance/` and run `sync-icon-sizes.sh` so 32/48/scalable dirs match the 24px menu artwork, plus `install-t3code-icon.sh` so T3 Code uses the matching monochrome `t3code.svg` icon (`Icon=t3code` and `StartupWMClass=com.t3tools.T3Code`).
3. Copy `macOS-cursor/` and `macOS-White/` cursors, `background` wallpaper, and GTK 3/4 `settings.ini` files from backup.
4. Install `/etc/dconf/profile/gdm` (if missing) and `/etc/dconf/db/gdm.d/00-aurora`, then run `sudo dconf update`.

## Depends on

- Module 00 only. The Pocillo GTK theme itself comes from dnf (module 01 installs `pocillo-gtk-theme`).

## Turn off

Skip freely. Stock Adwaita remains.

## Check

- Taskbar and menu icons look the same style.
- Lock screen and login screen use the dark theme and wallpaper.
