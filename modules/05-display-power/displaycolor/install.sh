#!/usr/bin/env bash
# Install Aurora Displays app, Night Light / True Tone CTM colour daemon,
# CTM helper service, gschema, desktop entries, and panel ICC profile.
# Needs sudo for /usr/local, /etc/systemd, /usr/share, and build deps.
set -euo pipefail

BACKUP_DIR="${BACKUP_DIR:-$HOME/Backups/aurora-setup-2026-12-13}"
repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
src_dir="$repo_dir/modules/05-display-power/displaycolor"

missing_pkgs=()
command -v gcc >/dev/null || missing_pkgs+=(gcc)
pkg-config --exists libdrm || missing_pkgs+=(libdrm-devel)
if [ "${#missing_pkgs[@]}" -gt 0 ]; then
  sudo dnf install -y "${missing_pkgs[@]}"
fi

build_dir="$(mktemp -d)"
trap 'rm -rf "$build_dir"' EXIT

read -r -a drm_flags <<< "$(pkg-config --cflags --libs libdrm)"
gcc -O2 -Wall -Wextra -Werror \
  -DALLOWED_UID="$(id -u)" \
  "$src_dir/aurora-ctm-helper.c" \
  "${drm_flags[@]}" -lm \
  -o "$build_dir/aurora-ctm-helper"

sudo install -Dm755 "$build_dir/aurora-ctm-helper" /usr/local/bin/aurora-ctm-helper
sudo install -Dm644 "$src_dir/aurora-ctm-helper.c" /usr/local/src/aurora/aurora-ctm-helper.c
sudo install -Dm755 "$src_dir/aurora-displays" /usr/local/bin/aurora-displays
sudo install -Dm755 "$src_dir/aurora-color-daemon" /usr/local/bin/aurora-color-daemon
sudo install -Dm755 "$src_dir/aurora-color-reset" /usr/local/bin/aurora-color-reset

sudo install -Dm644 "$src_dir/org.aurora.display.gschema.xml" \
  /usr/share/glib-2.0/schemas/org.aurora.display.gschema.xml
sudo glib-compile-schemas /usr/share/glib-2.0/schemas

sudo install -Dm644 "$src_dir/org.aurora.Displays.desktop" \
  /usr/share/applications/org.aurora.Displays.desktop
sudo install -Dm644 "$src_dir/org.aurora.NightLight.desktop" \
  /usr/share/applications/org.aurora.NightLight.desktop

icc_src="$BACKUP_DIR/05-display-power/Apple-Panel-fd0b0a06.icc"
if [ -f "$icc_src" ]; then
  sudo install -Dm644 "$icc_src" /usr/share/color/icc/aurora/Apple-Panel-fd0b0a06.icc
else
  echo "WARNING: $icc_src not found in backup; colord panel profile skipped." >&2
fi

sudo install -Dm644 "$src_dir/aurora-ctm.service" /etc/systemd/system/aurora-ctm.service
sudo install -Dm644 "$src_dir/aurora-color.service" /etc/systemd/user/aurora-color.service
sudo systemctl daemon-reload
sudo systemctl enable --now aurora-ctm.service

systemctl --user daemon-reload
systemctl --user enable --now aurora-color.service

echo "Aurora Displays and colour daemon installed."
