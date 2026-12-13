#!/usr/bin/env bash
# Install wdisplays user-locally (no sudo) and register a Displays entry.
# Budgie Control Center has no native display panel on Wayland/labwc:
# labwc does not provide the Mutter DisplayConfig interface that
# gnome-control-center-style panels use. wdisplays talks the
# wlr-output-management protocol instead, which labwc supports.
set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

if command -v wdisplays >/dev/null 2>&1; then
  echo "wdisplays already installed"
else
  (cd "$tmp" && dnf download wdisplays)
  rpm_file="$(find "$tmp" -name 'wdisplays-*.rpm' | head -n 1)"
  if [ -z "$rpm_file" ]; then
    echo "Failed to download wdisplays package" >&2
    exit 1
  fi
  mkdir -p "$tmp/root"
  (cd "$tmp/root" && rpm2cpio "$rpm_file" | cpio -idmv >/dev/null 2>&1)

  mkdir -p "$HOME/.local/bin" \
    "$HOME/.local/share/applications" \
    "$HOME/.local/share/icons/hicolor/scalable/apps" \
    "$HOME/.local/share/glib-2.0/schemas"
  cp "$tmp/root/usr/bin/wdisplays" "$HOME/.local/bin/wdisplays"
  cp "$tmp/root/usr/share/applications/network.cycles.wdisplays.desktop" \
    "$HOME/.local/share/applications/budgie-display-panel.desktop"
  cp "$tmp/root/usr/share/icons/hicolor/scalable/apps/network.cycles.wdisplays.svg" \
    "$HOME/.local/share/icons/hicolor/scalable/apps/"
  cp "$tmp/root/usr/share/glib-2.0/schemas/network.cycles.wdisplays.gschema.xml" \
    "$HOME/.local/share/glib-2.0/schemas/"
  glib-compile-schemas "$HOME/.local/share/glib-2.0/schemas/"
fi

cp "$repo_dir/budgie/display-panel/budgie-display-panel.desktop" \
  "$HOME/.local/share/applications/budgie-display-panel.desktop"

echo "Displays (wdisplays) installed. Launch with: gtk-launch budgie-display-panel"
