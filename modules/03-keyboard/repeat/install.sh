#!/usr/bin/env bash
# Install the key-repeat watcher as a user service (no sudo).
set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"

mkdir -p "$HOME/.local/bin" "$HOME/.config/systemd/user"
cp "$repo_dir/modules/03-keyboard/repeat/aurora-repeat-watcher.py" \
  "$HOME/.local/bin/aurora-repeat-watcher.py"
chmod +x "$HOME/.local/bin/aurora-repeat-watcher.py"
cp "$repo_dir/modules/03-keyboard/repeat/aurora-repeat-watcher.service" \
  "$HOME/.config/systemd/user/aurora-repeat-watcher.service"

systemctl --user daemon-reload
systemctl --user enable --now aurora-repeat-watcher.service

echo "aurora-repeat-watcher installed and started."
