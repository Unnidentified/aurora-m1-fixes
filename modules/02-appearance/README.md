# 02 Appearance

Dark Pocillo theme, Gruvbox-Mono icons, macOS cursor, wallpaper, and GDM look.

## Install

1. Apply the gsettings fragment:

   ```sh
   bash modules/02-appearance/apply-gsettings.sh
   ```

2. Icons: copy the theme from the backup zip (it already has the size sync applied), or install upstream Gruvbox-Mono, then run the sync script:

   ```sh
   rsync -a "$BACKUP_DIR/02-appearance/Gruvbox-Mono/" ~/.local/share/icons/Gruvbox-Mono/
   bash modules/02-appearance/sync-icon-sizes.sh
   rsync -a "$BACKUP_DIR/02-appearance/macOS-cursor/" ~/.local/share/icons/macOS/
   ```

   The sync script copies the 24px menu artwork over the 32/48/scalable dirs for pinned apps. The theme ships two artwork sets per app, so menu and taskbar looked different without it. Re-run after theme updates.

3. Wallpaper:

   ```sh
   cp "$BACKUP_DIR/02-appearance/background" ~/.config/background
   ```

   The picture-uri setting already points there (in the module 01 dconf dump).

4. GDM login screen look (needs sudo):

   ```sh
   sudo install -Dm644 modules/02-appearance/gdm/00-aurora /etc/dconf/db/gdm.d/00-aurora
   sudo dconf update
   ```

## Depends on

- Module 00 only. The Pocillo GTK theme itself comes from dnf (module 01 installs `pocillo-gtk-theme`).

## Turn off

Skip freely. Stock Adwaita remains.

## Check

- Taskbar and menu icons look the same style.
- Lock screen and login screen use the dark theme and wallpaper.
