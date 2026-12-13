#!/usr/bin/env bash
# Module 04: maccurves patched libinput plus scroll/palm env, touchpad fragment.
# Needs sudo during the maccurves build. BACKUP_DIR points at the extracted
# backup folder (holds a clean maccurves clone and the env file).
set -euo pipefail

BACKUP_DIR="${BACKUP_DIR:-$HOME/Backups/aurora-setup-2026-12-13}"
repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

mkdir -p "$HOME/Projects"
if [ -d "$BACKUP_DIR/04-touchpad/maccurves" ]; then
  rm -rf "$HOME/Projects/maccurves"
  cp -a "$BACKUP_DIR/04-touchpad/maccurves" "$HOME/Projects/maccurves"
  echo "Maccurves clone copied from backup."
else
  git clone https://github.com/NayamAmarshe/maccurves.git "$HOME/Projects/maccurves"
  echo "Maccurves cloned from upstream."
fi

(cd "$HOME/Projects/maccurves" && bash build.sh install)

mkdir -p "$HOME/.config/environment.d"
if [ -f "$BACKUP_DIR/04-touchpad/99-maccurves.conf" ]; then
  cp "$BACKUP_DIR/04-touchpad/99-maccurves.conf" \
    "$HOME/.config/environment.d/99-maccurves.conf"
  echo "Scroll/palm env copied from backup."
fi

bash "$repo_dir/modules/04-touchpad/apply-gsettings.sh"

echo "Module 04 done. Log out and back in for libinput settings to apply."
