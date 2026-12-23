#!/usr/bin/env bash
# Install GNOME Shell extensions, Cmd+C/Cmd+V helper, Linshot shortcuts,
# and dark bottom-taskbar layout.
set -euo pipefail

mod_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_dir="$(cd "$mod_dir/../.." && pwd)"

if [ ! -f "$HOME/.local/share/icons/Gruvbox-Mono/apps/scalable/t3code.svg" ] && \
   [ -x "$repo_dir/modules/02-appearance/install-t3code-icon.sh" ]; then
  bash "$repo_dir/modules/02-appearance/install-t3code-icon.sh"
fi

chmod +x "$mod_dir/apply-gnome-parity.py"
python3 "$mod_dir/apply-gnome-parity.py"
