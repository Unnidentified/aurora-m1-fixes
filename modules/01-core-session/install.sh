#!/usr/bin/env bash
# Module 01: Budgie on labwc session, icon patches, custom labwc, shim, settings.
# Needs sudo for dnf and system installs. BACKUP_DIR points at the extracted
# backup folder (for dconf dump and labwc config); without it those two
# restores are skipped with a warning.
set -euo pipefail

BACKUP_DIR="${BACKUP_DIR:-$HOME/Backups/aurora-setup-2026-12-13}"
repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
mod_dir="$repo_dir/modules/01-core-session"

echo "==> Installing Budgie packages and build dependencies"
sudo dnf install -y budgie-desktop budgie-session budgie-control-center \
  budgie-desktop-view budgie-desktop-defaults budgie-desktop-services \
  budgie-display-configurator budgie-backgrounds f45-backgrounds-budgie \
  desktop-backgrounds-budgie pocillo-gtk-theme gtklock pam_oo7 \
  xdg-desktop-portal-wlr git meson ninja-build gcc vala dnf5-plugins
sudo dnf builddep -y --enable-repo=fedora-source,updates-source \
  budgie-desktop labwc

echo "==> Building icon-tasklist patches (0001-0003)"
work_dir="$(mktemp -d)"
trap 'rm -rf "$work_dir"' EXIT
git clone --depth 1 --branch v10.10.4 \
  https://github.com/BuddiesOfBudgie/budgie-desktop.git "$work_dir/budgie-desktop"
git -C "$work_dir/budgie-desktop" -c user.name=agent -c user.email=agent@localhost \
  am "$mod_dir/patches/"*.patch
meson setup "$work_dir/budgie-build" "$work_dir/budgie-desktop" \
  --prefix=/usr --buildtype=release
ninja -C "$work_dir/budgie-build" \
  src/panel/applets/icon-tasklist/libicontasklistapplet.so
system_lib=/usr/lib64/budgie-desktop/plugins/org.budgie-desktop.applet.icon-tasklist/libicontasklistapplet.so
if [ ! -f "$system_lib.bak" ]; then
  sudo cp -a "$system_lib" "$system_lib.bak"
fi
sudo install -m755 \
  "$work_dir/budgie-build/src/panel/applets/icon-tasklist/libicontasklistapplet.so" \
  "$system_lib"

echo "==> Building custom labwc (3-finger swipes) and notch/swipe watchers"
git clone --depth 1 --branch 0.20.3 \
  https://github.com/labwc/labwc.git "$work_dir/labwc"
git -C "$work_dir/labwc" apply "$mod_dir/labwc/pr3227-rebased-onto-0.20.3.patch"
meson setup "$work_dir/labwc-build" "$work_dir/labwc" \
  --prefix=/usr/local --buildtype=release
ninja -C "$work_dir/labwc-build"
sudo install -m755 "$work_dir/labwc-build/src/labwc" /usr/local/bin/labwc
sudo install -Dm755 "$mod_dir/labwc/aurora-swipe-binds" /usr/local/bin/aurora-swipe-binds
sudo install -Dm755 "$mod_dir/labwc/aurora-notch-margin" /usr/local/bin/aurora-notch-margin

echo "==> Display shim and labwc config"
mkdir -p "$HOME/.config/budgie-desktop"
install -Dm644 "$mod_dir/files/display-config-shim.toml" \
  "$HOME/.config/budgie-desktop/display-config-shim.toml"

if [ -f "$BACKUP_DIR/01-core-session/dconf-settings.ini" ]; then
  sed "s|/home/gefaaass/|$HOME/|g" \
    "$BACKUP_DIR/01-core-session/dconf-settings.ini" | dconf load /
  echo "Settings restored from backup dump."
else
  echo "WARNING: backup dconf dump not found, settings stay at defaults." >&2
fi

mkdir -p "$HOME/.config/budgie-desktop/labwc"
if [ -d "$BACKUP_DIR/01-core-session/labwc-config" ]; then
  rsync -a --exclude 'rc.xml.bak-*' \
    "$BACKUP_DIR/01-core-session/labwc-config/" \
    "$HOME/.config/budgie-desktop/labwc/"
  echo "Labwc config restored from backup."
else
  cat > "$HOME/.config/budgie-desktop/labwc/autostart" <<'EOF'
#!/bin/sh
wlr-randr --output eDP-1 --mode 3476x2256 --scale 2
/usr/local/bin/aurora-notch-margin --watch >/dev/null 2>&1 &
/usr/local/bin/aurora-swipe-binds --watch >/dev/null 2>&1 &
EOF
  chmod +x "$HOME/.config/budgie-desktop/labwc/autostart"
  echo "WARNING: labwc config not in backup, wrote minimal autostart." >&2
fi

# Window shortcuts fragment (Super = Cmd).
bash "$mod_dir/apply-gsettings.sh"

echo "Module 01 done. Log out, pick Budgie Desktop at the login screen, log in."
echo "Then run the other modules. See GUIDE-INSTALL.md for the full order."
