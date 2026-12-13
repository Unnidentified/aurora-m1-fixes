#!/bin/sh
# Discover the graphical session's Wayland socket and logind session id,
# conditionally enable nocapsosd preload if installed, and exec budgie-daemon.
# Used by aurora-budgie-daemon.service.
runtime_dir="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}"
wayland_display="${WAYLAND_DISPLAY:-}"
if [ -z "$wayland_display" ]; then
  for s in "$runtime_dir"/wayland-*; do
    case "$s" in
      *.lock) continue ;;
    esac
    [ -e "$s" ] || continue
    wayland_display=$(basename "$s")
    break
  done
fi
export WAYLAND_DISPLAY="$wayland_display"

session_id=$(loginctl list-sessions --no-legend | awk -v u="$(whoami)" '$3 == u && $4 == "seat0" {print $1; exit}')
if [ -n "$session_id" ]; then
  export XDG_SESSION_ID="$session_id"
fi

if [ -f "$HOME/.local/lib/nocapsosd.so" ]; then
  export LD_PRELOAD="$HOME/.local/lib/nocapsosd.so${LD_PRELOAD:+:$LD_PRELOAD}"
fi

exec "$HOME/.local/bin/budgie-daemon"
