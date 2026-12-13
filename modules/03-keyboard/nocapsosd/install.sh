#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$HOME/.local/lib" "$HOME/.local/share/applications"

gcc -shared -fPIC -O2 -Wall -Wextra -Werror "$HERE/nocapsosd.c" -o "$HOME/.local/lib/nocapsosd.so"

desktop="$HOME/.local/share/applications/org.buddiesofbudgie.BudgieDaemon.desktop"
if systemctl --user is-enabled aurora-budgie-daemon.service >/dev/null 2>&1 || \
   [ -f "$HOME/.config/systemd/user/aurora-budgie-daemon.service" ]; then
  # Module 07 service owns budgie-daemon; keep session autostart hidden and
  # let the service unit/launcher apply nocapsosd.so.
  if [ -f "$desktop" ]; then
    if ! grep -q '^Hidden=true$' "$desktop"; then
      echo 'Hidden=true' >> "$desktop"
    fi
  else
    sed "s|@HOME@|$HOME|g" "$HERE/org.buddiesofbudgie.BudgieDaemon.desktop.in" > "$desktop"
    echo 'Hidden=true' >> "$desktop"
  fi
  systemctl --user restart aurora-budgie-daemon.service 2>/dev/null || true
else
  sed "s|@HOME@|$HOME|g" "$HERE/org.buddiesofbudgie.BudgieDaemon.desktop.in" > "$desktop"
fi

echo "Installed nocapsosd.so and updated BudgieDaemon desktop override."
