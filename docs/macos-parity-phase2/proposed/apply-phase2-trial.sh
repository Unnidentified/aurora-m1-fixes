#!/usr/bin/env bash
# Phase 2 macOS-parity trial (issue #9). Run on the Linux/Budgie host.
# Usage:
#   ./apply-phase2-trial.sh             ICC + touchpad gsettings only
#   ./apply-phase2-trial.sh --display   also A/B the macOS-default shim
# Every change is backed up or a single gsettings command to undo.
# See ../EVALUATION.md for rationale and the verification checklist.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# --- Per-panel ICC -> colord user profile dir (persists across reboots) ---
ICC_DST="${XDG_DATA_HOME:-$HOME/.local/share}/color/icc"
mkdir -p "$ICC_DST"
install -Dm644 "$HERE/MacBookPro18-3-panel.icc" "$ICC_DST/MacBookPro18-3-panel.icc"
echo "Installed ICC to $ICC_DST/MacBookPro18-3-panel.icc"
if command -v colormgr >/dev/null 2>&1; then
  echo "colord present. Assign + verify with:"
  echo "  colormgr get-devices | grep -A2 -i display"
  echo "  # then set this profile for the eDP device in Budgie Color settings,"
  echo "  # or: colormgr device-set-profile <device-id> <profile-id>"
else
  echo "colormgr not found: install colord, then assign the profile above."
fi

# --- Touchpad behaviour matched to macOS defaults (tap + natural scroll) ---
# Undo: gsettings reset org.gnome.desktop.peripherals.touchpad tap-to-click
#       gsettings reset org.gnome.desktop.peripherals.touchpad natural-scroll
gsettings set org.gnome.desktop.peripherals.touchpad tap-to-click true
gsettings set org.gnome.desktop.peripherals.touchpad natural-scroll true
echo "Touchpad: tap-to-click=true, natural-scroll=true (macOS defaults)."

# --- Optional: automatic brightness (only if the schema/key exists) ---
POWER_SCHEMA="org.gnome.settings-daemon.plugins.power"
if gsettings list-keys "$POWER_SCHEMA" 2>/dev/null | grep -qx "ambient-enabled"; then
  gsettings set "$POWER_SCHEMA" ambient-enabled true
  echo "Ambient auto-brightness enabled."
else
  echo "No ambient-enabled key on this system; ALS trial skipped (see EVALUATION.md)."
fi

# --- Optional display A/B (backs up the live shim first) ---
if [[ "${1:-}" == "--display" ]]; then
  SHIM="$HOME/.config/budgie-desktop/display-config-shim.toml"
  if [[ -f "$SHIM" ]]; then
    cp -a "$SHIM" "$SHIM.bak-phase2"
    echo "Backed up live shim to $SHIM.bak-phase2"
  fi
  install -Dm644 "$HERE/display-config-shim.macos-default.toml" "$SHIM"
  echo "Installed macOS-default shim (3024x1964 @ 120 Hz, 2.0x)."
  echo "Roll back: cp -a $SHIM.bak-phase2 $SHIM   (then restart Budgie session)"
else
  echo "Display shim unchanged. Re-run with --display to A/B 1512x982 logical."
fi

echo "Done. Work through the persistence checklist in ../EVALUATION.md."
