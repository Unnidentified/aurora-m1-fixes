#!/usr/bin/env bash
# Install GNOME Shell 1:1 Budgie parity extensions, Cmd+C/Cmd+V helper,
# Linshot shortcuts, and dark bottom-taskbar layout. Leaves Budgie intact as a
# fallback session at GDM.
set -euo pipefail

mod_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_dir="$(cd "$mod_dir/../.." && pwd)"

if [ ! -f "$HOME/.local/share/icons/Gruvbox-Mono/apps/scalable/t3code.svg" ] && \
   [ -x "$repo_dir/modules/02-appearance/install-t3code-icon.sh" ]; then
  bash "$repo_dir/modules/02-appearance/install-t3code-icon.sh"
fi

chmod +x "$mod_dir/apply-gnome-parity.py"
python3 "$mod_dir/apply-gnome-parity.py"

echo ""
echo "Optional: to make GNOME the default GDM session while keeping Budgie as fallback:"
echo "  sudo tee /var/lib/AccountsService/users/\$USER <<'EOF'"
echo "  [User]"
echo "  Session=gnome"
echo "  EOF"
