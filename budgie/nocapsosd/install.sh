#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$HOME/.local/lib" "$HOME/.local/share/applications"

gcc -shared -fPIC -O2 "$HERE/nocapsosd.c" -o "$HOME/.local/lib/nocapsosd.so"

sed "s|@HOME@|$HOME|g" "$HERE/org.buddiesofbudgie.BudgieDaemon.desktop.in" \
  > "$HOME/.local/share/applications/org.buddiesofbudgie.BudgieDaemon.desktop"

echo "Installed nocapsosd.so and BudgieDaemon desktop override. Log out and back in to apply."
