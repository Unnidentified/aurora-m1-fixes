#!/usr/bin/env bash
# Install the brightness-zero panel-off watcher as a user service (no sudo).
# Builds aurora-dpms from source: needs gcc, wayland-scanner and
# wayland-client development files (pkg-config wayland-client).
set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
src_dir="$repo_dir/modules/05-display-power/brightnessoff"
build_dir="$(mktemp -d)"
trap 'rm -rf "$build_dir"' EXIT

wayland-scanner client-header \
  "$src_dir/wlr-output-power-management-unstable-v1.xml" \
  "$build_dir/wlr-output-power-management-unstable-v1-client-protocol.h"
wayland-scanner private-code \
  "$src_dir/wlr-output-power-management-unstable-v1.xml" \
  "$build_dir/wlr-output-power-management-unstable-v1-protocol.c"
read -r -a pkg_flags <<< "$(pkg-config --cflags --libs wayland-client)"
gcc -O2 -Wall -Wextra \
  -I"$build_dir" \
  "$src_dir/aurora-dpms.c" \
  "$build_dir/wlr-output-power-management-unstable-v1-protocol.c" \
  "${pkg_flags[@]}" \
  -o "$build_dir/aurora-dpms"

mkdir -p "$HOME/.local/bin" "$HOME/.config/systemd/user"
cp "$build_dir/aurora-dpms" "$HOME/.local/bin/aurora-dpms"
cp "$src_dir/aurora-brightness-off.py" "$HOME/.local/bin/aurora-brightness-off.py"
chmod +x "$HOME/.local/bin/aurora-brightness-off.py"
cp "$src_dir/aurora-brightness-off.service" \
  "$HOME/.config/systemd/user/aurora-brightness-off.service"

systemctl --user daemon-reload
systemctl --user enable --now aurora-brightness-off.service

"$HOME/.local/bin/aurora-dpms" get || true
echo "aurora-brightness-off installed and started."
