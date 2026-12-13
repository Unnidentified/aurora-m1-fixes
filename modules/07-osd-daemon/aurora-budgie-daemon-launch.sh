#!/bin/sh
# Discover the graphical session's Wayland socket and logind session id,
# then exec the patched budgie-daemon. Used by aurora-budgie-daemon.service.
wayland_display=""
for s in /run/user/1000/wayland-*; do
  case "$s" in
    *.lock) continue ;;
  esac
  wayland_display=$(basename "$s")
  break
done
export WAYLAND_DISPLAY="$wayland_display"

session_id=$(loginctl list-sessions --no-legend | awk -v u="$(whoami)" '$3 == u && $4 == "seat0" {print $1; exit}')
export XDG_SESSION_ID="$session_id"

exec /home/gefaaass/.local/bin/budgie-daemon
