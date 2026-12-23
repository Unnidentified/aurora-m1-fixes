#!/usr/bin/env bash
# Module 04: maccurves patched libinput plus scroll/palm env, touchpad fragment.
# Needs sudo for build dependencies and system libinput install. BACKUP_DIR
# points at the extracted backup folder (holds a clean maccurves clone and env).
set -euo pipefail

BACKUP_DIR="${BACKUP_DIR:-$HOME/Backups/aurora-setup-2026-12-13}"
repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

echo "==> Ensuring maccurves build dependencies"
sudo dnf install -y git meson ninja-build pkgconf-pkg-config gcc \
  libinput-devel libevdev-devel systemd-devel mtdev-devel libwacom-devel

mkdir -p "$HOME/Projects"
if [ -d "$BACKUP_DIR/04-touchpad/maccurves" ]; then
  rm -rf "$HOME/Projects/maccurves"
  cp -a "$BACKUP_DIR/04-touchpad/maccurves" "$HOME/Projects/maccurves"
  echo "Maccurves clone copied from backup."
else
  rm -rf "$HOME/Projects/maccurves"
  git clone https://github.com/NayamAmarshe/maccurves.git "$HOME/Projects/maccurves"
  echo "Maccurves cloned from upstream."
fi

(cd "$repo_dir/modules/04-touchpad" && bash install-libinput.sh)

if [ -f "$BACKUP_DIR/04-touchpad/macos-scroll-scale.txt" ]; then
  sudo mkdir -p /etc/libinput
  sudo install -m644 "$BACKUP_DIR/04-touchpad/macos-scroll-scale.txt" \
    /etc/libinput/macos-scroll-scale
fi

echo "==> Compiling & installing Force Touch daemon + haptic helpers"
gcc -O2 -Wall -Wextra -Werror -pthread "$repo_dir/modules/04-touchpad/aurora-force-touchd.c" \
  -lm -o /tmp/aurora-force-touchd
sudo install -m755 /tmp/aurora-force-touchd /usr/local/bin/aurora-force-touchd
rm -f /tmp/aurora-force-touchd

sudo install -m755 "$repo_dir/modules/04-touchpad/aurora-trackpad-helper" \
  /usr/local/bin/aurora-trackpad-helper
sudo install -m755 "$repo_dir/modules/04-touchpad/aurora-trackpad" \
  /usr/local/bin/aurora-trackpad
sudo install -m755 "$repo_dir/modules/04-touchpad/aurora-trackpad-sleep" \
  /usr/lib/systemd/system-sleep/aurora-trackpad
sudo install -m644 "$repo_dir/modules/04-touchpad/aurora-force-touch.service" \
  /etc/systemd/system/aurora-force-touch.service
sudo install -m644 "$repo_dir/modules/04-touchpad/aurora-trackpad-boot.service" \
  /etc/systemd/system/aurora-trackpad-boot.service
sudo install -m644 "$repo_dir/modules/04-touchpad/99-aurora-force-touch.rules" \
  /etc/udev/rules.d/99-aurora-force-touch.rules
sudo mkdir -p /etc/libinput
sudo install -m644 "$repo_dir/modules/04-touchpad/aurora-trackpad.quirks" \
  /etc/libinput/local-overrides.quirks
sudo install -m644 "$repo_dir/modules/04-touchpad/org.aurora.trackpad.policy" \
  /usr/share/polkit-1/actions/org.aurora.trackpad.policy
sudo install -m644 "$repo_dir/modules/04-touchpad/org.aurora.Trackpad.desktop" \
  /usr/share/applications/org.aurora.Trackpad.desktop
sudo systemctl daemon-reload
sudo systemctl enable aurora-trackpad-boot.service || true

sudo rm -f /etc/modprobe.d/apple-trackpad-haptics.conf
sudo install -m644 "$repo_dir/modules/04-touchpad/99-apple-trackpad-haptics.rules" \
  /etc/udev/rules.d/99-apple-trackpad-haptics.rules
sudo udevadm control --reload-rules
for node in /sys/bus/hid/drivers/hid-apple-mtp-haptic/*/click_strength; do
  [ -w "$node" ] || [ -e "$node" ] || continue
  printf '%s' "6,3" | sudo tee "$node" >/dev/null
done
if [ -f /sys/module/hid_magicmouse/parameters/haptic_press ]; then
  printf '%s' N | sudo tee /sys/module/hid_magicmouse/parameters/haptic_press >/dev/null || true
  printf '%s' medium | sudo tee /sys/module/hid_magicmouse/parameters/haptic_click_level >/dev/null || true
fi

mkdir -p "$HOME/.config/environment.d"
if [ -f "$BACKUP_DIR/04-touchpad/99-maccurves.conf" ]; then
  cp "$BACKUP_DIR/04-touchpad/99-maccurves.conf" \
    "$HOME/.config/environment.d/99-maccurves.conf"
  echo "Scroll/palm env copied from backup."
else
  cat > "$HOME/.config/environment.d/99-maccurves.conf" <<'EOF'
LIBINPUT_TOUCHPAD_PALM=stock
LIBINPUT_TOUCHPAD_SCROLL_SCALE=0.25
LIBINPUT_TOUCHPAD_SCROLL_CURVE=product834
LIBINPUT_TOUCHPAD_SCROLL_SLIDER=0.3125
EOF
  echo "Wrote default 99-maccurves.conf."
fi

bash "$repo_dir/modules/04-touchpad/apply-gsettings.sh"

echo "Module 04 done. Log out and back in for libinput settings to apply."
