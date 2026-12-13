#!/usr/bin/env bash
# Module 09: Brave + profile, Flatpak apps, LocalSend firewall ports.
# Needs sudo for dnf and firewall-cmd. BACKUP_DIR points at the extracted
# backup folder.
set -euo pipefail

BACKUP_DIR="${BACKUP_DIR:-$HOME/Backups/aurora-setup-2026-12-13}"

echo "==> Brave"
sudo dnf install -y brave-origin-nightly
if [ -d "$BACKUP_DIR/09-apps/BraveSoftware" ]; then
  mkdir -p "$HOME/.config/BraveSoftware"
  rsync -a "$BACKUP_DIR/09-apps/BraveSoftware/" "$HOME/.config/BraveSoftware/"
  echo "Brave profile restored from backup (private data, keep the zip private)."
else
  echo "WARNING: Brave profile not in backup, starting fresh." >&2
fi

echo "==> Flatpak apps"
flatpak remote-add --if-not-exists flathub \
  https://dl.flathub.org/repo/flathub.flatpakrepo
if [ -f "$BACKUP_DIR/09-apps/flatpak-apps.txt" ]; then
  while read -r app; do
    [ -n "$app" ] || continue
    flatpak install -y flathub "$app"
  done < "$BACKUP_DIR/09-apps/flatpak-apps.txt"
fi

echo "==> LocalSend firewall ports"
sudo firewall-cmd --permanent --zone=public \
  --add-port=53317/tcp --add-port=53317/udp
sudo firewall-cmd --reload

echo "Module 09 done. Enable Widevine in brave://settings if Spotify asks."
