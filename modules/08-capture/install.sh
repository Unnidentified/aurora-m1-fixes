#!/usr/bin/env bash
# Install Linshot and its icons from the backup zip and bind Super+Shift+3/4.
# BACKUP_DIR points at the extracted backup folder (default below).
set -euo pipefail

BACKUP_DIR="${BACKUP_DIR:-$HOME/Backups/aurora-setup-2026-12-13}"
payload="$BACKUP_DIR/08-capture"

if [ ! -f "$payload/linshot" ]; then
  echo "Linshot binary not found in $payload" >&2
  echo "Extract the backup zip first and check BACKUP_DIR." >&2
  exit 1
fi

mkdir -p "$HOME/.local/bin" "$HOME/.local/share/applications"
# A running Linshot picker holds the binary (ETXTBSY on overwrite).
pkill -x linshot || true
sleep 1
cp "$payload/linshot" "$HOME/.local/bin/linshot"
chmod +x "$HOME/.local/bin/linshot"

sed "s|/home/gefaaass/|$HOME/|g" "$payload/io.github.linshot.Linshot.desktop" \
  > "$HOME/.local/share/applications/io.github.linshot.Linshot.desktop"

if [ -d "$payload/icons" ]; then
  icon_dest="$HOME/.local/share/icons/hicolor/scalable/apps"
  mkdir -p "$icon_dest"
  cp "$payload/icons/"*.svg "$icon_dest/"
  if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -f "$HOME/.local/share/icons/hicolor" 2>/dev/null || true
  fi
fi

# Binds via Gio with full paths (short names crash the bridge sync).
# Existing binds are preserved; only the two Linshot slots are set.
python3 - "$HOME" <<'PYEOF'
import sys

import gi

gi.require_version("Gio", "2.0")
from gi.repository import Gio

home = sys.argv[1]
base = "/org/buddiesofbudgie/settings-daemon/plugins/media-keys/custom-keybindings"
mk = Gio.Settings.new("org.buddiesofbudgie.settings-daemon.plugins.media-keys")
paths = mk.get_strv("custom-keybindings")

def ensure(slot, name, binding, command):
    path = f"{base}/{slot}/"
    settings = Gio.Settings.new_with_path(
        "org.buddiesofbudgie.settings-daemon.plugins.media-keys.custom-keybinding", path
    )
    settings.set_string("name", name)
    settings.set_string("binding", binding)
    settings.set_string("command", command)
    if path not in paths:
        paths.append(path)

ensure("custom0", "Linshot region screenshot", "<Super><Shift>4",
       f"{home}/.local/bin/linshot region")
ensure("custom1", "Linshot full screenshot", "<Super><Shift>3",
       f"{home}/.local/bin/linshot full")
mk.set_strv("custom-keybindings", paths)
PYEOF

cp "$(dirname "${BASH_SOURCE[0]}")/aurora-screenshot-binds.py" \
  "$HOME/.local/bin/aurora-screenshot-binds.py"
chmod +x "$HOME/.local/bin/aurora-screenshot-binds.py"
mkdir -p "$HOME/.config/systemd/user"
cp "$(dirname "${BASH_SOURCE[0]}")/aurora-screenshot-binds.service" \
  "$HOME/.config/systemd/user/aurora-screenshot-binds.service"
systemctl --user daemon-reload
systemctl --user enable --now aurora-screenshot-binds.service

echo "Linshot installed. Super+Shift+4 region, Super+Shift+3 full."
echo "Screenshot bind watcher installed (strips old grim binds that shadow Linshot)."
