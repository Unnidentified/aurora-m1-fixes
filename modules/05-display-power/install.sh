#!/usr/bin/env bash
# Module 05: brightness-zero off watcher, Aurora Displays & colour daemon,
# tuned-ppd power profiles, and 80% battery charge cap.
set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
mod_dir="$repo_dir/modules/05-display-power"

bash "$mod_dir/brightnessoff/install.sh"
bash "$mod_dir/displaycolor/install.sh"

echo "==> Swapping power-profiles-daemon -> tuned-ppd"
if rpm -q power-profiles-daemon >/dev/null 2>&1; then
  sudo dnf swap -y power-profiles-daemon tuned-ppd
else
  sudo dnf install -y tuned-ppd
fi
sudo systemctl enable --now tuned-ppd

cap_path="/sys/class/power_supply/macsmc-battery/charge_control_end_threshold"
if [ -w "$cap_path" ] || sudo test -e "$cap_path"; then
  echo 80 | sudo tee "$cap_path" >/dev/null
  echo "Battery charge cap set to 80%."
fi

echo "Module 05 done."
