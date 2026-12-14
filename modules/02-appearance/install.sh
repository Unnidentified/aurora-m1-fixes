#!/usr/bin/env bash
# Module 02: appearance fragment, icon theme sync, cursors, wallpaper, GDM look.
# Needs sudo for GDM dconf database update. BACKUP_DIR points at the
# extracted backup folder.
set -euo pipefail

BACKUP_DIR="${BACKUP_DIR:-$HOME/Backups/aurora-setup-2026-12-13}"
repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
mod_dir="$repo_dir/modules/02-appearance"

bash "$mod_dir/apply-gsettings.sh"

theme_src="$BACKUP_DIR/02-appearance/Gruvbox-Mono"
if [ -d "$theme_src" ]; then
  mkdir -p "$HOME/.local/share/icons/Gruvbox-Mono"
  rsync -a "$theme_src/" "$HOME/.local/share/icons/Gruvbox-Mono/"
  echo "Gruvbox-Mono copied from backup."
else
  echo "WARNING: theme not in backup at $theme_src, install Gruvbox-Mono upstream first." >&2
fi
bash "$mod_dir/sync-icon-sizes.sh"
bash "$mod_dir/install-t3code-icon.sh"

cursor_src="$BACKUP_DIR/02-appearance/macOS-cursor"
if [ -d "$cursor_src" ]; then
  mkdir -p "$HOME/.local/share/icons/macOS"
  rsync -a "$cursor_src/" "$HOME/.local/share/icons/macOS/"
fi

cursor_white_src="$BACKUP_DIR/02-appearance/macOS-White"
if [ -d "$cursor_white_src" ]; then
  mkdir -p "$HOME/.local/share/icons/macOS-White"
  rsync -a "$cursor_white_src/" "$HOME/.local/share/icons/macOS-White/"
fi

if [ -f "$BACKUP_DIR/02-appearance/background" ]; then
  cp "$BACKUP_DIR/02-appearance/background" "$HOME/.config/background"
elif [ -f "$repo_dir/docs/screenshots/wallpaper.jpg" ]; then
  cp "$repo_dir/docs/screenshots/wallpaper.jpg" "$HOME/.config/background"
fi

if [ -f "$BACKUP_DIR/02-appearance/gtk3-settings.ini" ]; then
  mkdir -p "$HOME/.config/gtk-3.0"
  cp "$BACKUP_DIR/02-appearance/gtk3-settings.ini" "$HOME/.config/gtk-3.0/settings.ini"
fi
if [ -f "$BACKUP_DIR/02-appearance/gtk4-settings.ini" ]; then
  mkdir -p "$HOME/.config/gtk-4.0"
  cp "$BACKUP_DIR/02-appearance/gtk4-settings.ini" "$HOME/.config/gtk-4.0/settings.ini"
fi

echo "==> GDM login screen dconf"
if [ ! -f /etc/dconf/profile/gdm ]; then
  printf 'user-db:gdm\nsystem-db:gdm\nsystem-db:local\nsystem-db:site\nsystem-db:distro\n' | \
    sudo tee /etc/dconf/profile/gdm >/dev/null
fi
sudo install -Dm644 "$mod_dir/gdm/00-aurora" /etc/dconf/db/gdm.d/00-aurora
sudo dconf update

echo "Module 02 done. Restart budgie-panel or log in again for icon changes."
