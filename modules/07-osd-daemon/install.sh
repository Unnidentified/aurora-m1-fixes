#!/usr/bin/env bash
# Install the patched budgie-daemon (show-osd toggle, patch 0004) and run it
# as aurora-budgie-daemon.service. Uses prebuilt binaries from BACKUP_DIR when
# available, or builds from the fork branch (requires meson, ninja, valac,
# and budgie-desktop build deps). Preserves nocapsosd preload if installed.
set -euo pipefail

BACKUP_DIR="${BACKUP_DIR:-$HOME/Backups/aurora-setup-2026-12-13}"
repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
mod_dir="$repo_dir/modules/07-osd-daemon"

lib_dir="$HOME/.local/lib/budgie-osd"
bin_dest="$HOME/.local/bin/budgie-daemon"
schema_dest="$HOME/.local/share/glib-2.0/schemas/org.buddiesofbudgie.budgie-daemon.gschema.xml"
desktop_dest="$HOME/.local/share/applications/org.buddiesofbudgie.BudgieDaemon.desktop"
payload="$BACKUP_DIR/07-osd-daemon"

mkdir -p "$HOME/.local/bin" "$lib_dir" "$(dirname "$schema_dest")" "$(dirname "$desktop_dest")" \
  "$HOME/.config/systemd/user"

# Stop any running copy first: cp cannot overwrite a running executable.
systemctl --user stop aurora-budgie-daemon.service 2>/dev/null || true
pkill -x budgie-daemon || true
sleep 1

if [ -f "$payload/budgie-daemon" ] && [ -f "$payload/libgvc.so" ] && \
   [ -f "$payload/org.buddiesofbudgie.budgie-daemon.gschema.xml" ]; then
  echo "==> Installing prebuilt patched budgie-daemon from backup"
  cp "$payload/budgie-daemon" "$bin_dest"
  chmod +x "$bin_dest"
  cp "$payload/libgvc.so" "$lib_dir/libgvc.so"
  cp "$payload/org.buddiesofbudgie.budgie-daemon.gschema.xml" "$schema_dest"
else
  echo "==> Building patched budgie-daemon from source"
  work_dir="${XDG_CACHE_HOME:-$HOME/.cache}/aurora-osd-daemon"
  src_dir="$work_dir/budgie-desktop"
  build_dir="$work_dir/build"

  if [ -d "$src_dir/.git" ]; then
    git -C "$src_dir" fetch origin add-osd-toggle
    git -C "$src_dir" checkout add-osd-toggle
    git -C "$src_dir" pull --ff-only
  else
    mkdir -p "$work_dir"
    git clone --branch add-osd-toggle --depth 5 \
      https://github.com/Unnidentified/budgie-desktop.git "$src_dir"
  fi
  git -C "$src_dir" submodule update --init

  if [ ! -f "$build_dir/build.ninja" ]; then
    meson setup "$build_dir" "$src_dir" --prefix=/usr --buildtype=release
  fi
  ninja -C "$build_dir" src/daemon/budgie-daemon

  cp "$build_dir/src/daemon/budgie-daemon" "$bin_dest"
  cp "$build_dir/subprojects/gvc/libgvc.so" "$lib_dir/libgvc.so"
  cp "$src_dir/src/daemon/org.buddiesofbudgie.budgie-daemon.gschema.xml" "$schema_dest"
fi

glib-compile-schemas "$HOME/.local/share/glib-2.0/schemas"

exec_env="LD_LIBRARY_PATH=$lib_dir"
if [ -f "$HOME/.local/lib/nocapsosd.so" ]; then
  exec_env="LD_PRELOAD=$HOME/.local/lib/nocapsosd.so $exec_env"
fi

# Desktop override: Hidden=true stops the session autostarting a second copy;
# aurora-budgie-daemon.service owns the daemon instead (a manually launched
# daemon dies with the cgroup that launched it, taking swayidle and wallpaper).
{
  echo "[Desktop Entry]"
  echo "Type=Application"
  echo "Name=Budgie Background Services"
  echo "Exec=env $exec_env $bin_dest"
  echo "Terminal=false"
  echo "Categories=GNOME;GTK;System;Core;"
  echo "NoDisplay=true"
  echo "StartupNotify=true"
  echo "X-GNOME-AutoRestart=true"
  echo "X-GNOME-Autostart-Notify=true"
  echo "X-GNOME-Autostart-Phase=Desktop"
  echo "OnlyShowIn=Budgie"
  echo "Hidden=true"
} > "$desktop_dest"

{
  echo "[Unit]"
  echo "Description=Budgie daemon (patched, show-osd toggle) with auto-restart"
  echo "After=graphical-session.target"
  echo ""
  echo "[Service]"
  echo "ExecCondition=/bin/sh -c 'case \"\${XDG_CURRENT_DESKTOP:-}\" in *[Bb]udgie*) exit 0;; *) exit 1;; esac'"
  echo "ExecStart=%h/.local/bin/aurora-budgie-daemon-launch.sh"
  echo "Environment=LD_LIBRARY_PATH=$lib_dir"
  echo "Environment=XDG_SESSION_TYPE=wayland"
  echo "Restart=always"
  echo "RestartSec=2"
  echo ""
  echo "[Install]"
  echo "WantedBy=default.target"
} > "$HOME/.config/systemd/user/aurora-budgie-daemon.service"

gsettings set org.buddiesofbudgie.budgie-daemon show-osd false

cp "$mod_dir/aurora-budgie-daemon-launch.sh" \
  "$HOME/.local/bin/aurora-budgie-daemon-launch.sh"
chmod +x "$HOME/.local/bin/aurora-budgie-daemon-launch.sh"

systemctl --user daemon-reload
systemctl --user reset-failed aurora-budgie-daemon.service || true
systemctl --user enable --now aurora-budgie-daemon.service

echo "Patched daemon installed as aurora-budgie-daemon.service, show-osd=false set."
systemctl --user --no-pager status aurora-budgie-daemon.service | head -n 6
