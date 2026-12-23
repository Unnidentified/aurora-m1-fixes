#!/usr/bin/env bash
# Install the brightness-zero panel-off watcher as a user service (GNOME Mutter).
set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
src_dir="$repo_dir/modules/05-display-power/brightnessoff"

mkdir -p "$HOME/.local/bin" "$HOME/.config/systemd/user"
cp "$src_dir/aurora-brightness-off.py" "$HOME/.local/bin/aurora-brightness-off.py"
chmod +x "$HOME/.local/bin/aurora-brightness-off.py"
cp "$src_dir/aurora-brightness-off.service" \
  "$HOME/.config/systemd/user/aurora-brightness-off.service"

systemctl --user daemon-reload
systemctl --user enable --now aurora-brightness-off.service

echo "aurora-brightness-off installed and started."
