#!/usr/bin/env bash
# Build the patched budgie-daemon (show-osd toggle, patch 0004) from the
# fork branch and install it user-locally via a BudgieDaemon desktop
# override, preserving the nocapsosd LD_PRELOAD. No sudo needed.
# Needs: git, meson, ninja, valac and the budgie-desktop build deps.
set -euo pipefail

work_dir="${XDG_CACHE_HOME:-$HOME/.cache}/aurora-osd-daemon"
src_dir="$work_dir/budgie-desktop"
build_dir="$work_dir/build"
lib_dir="$HOME/.local/lib/budgie-osd"
bin_dest="$HOME/.local/bin/budgie-daemon"
schema_dest="$HOME/.local/share/glib-2.0/schemas/org.buddiesofbudgie.budgie-daemon.gschema.xml"
desktop_dest="$HOME/.local/share/applications/org.buddiesofbudgie.BudgieDaemon.desktop"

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

mkdir -p "$HOME/.local/bin" "$lib_dir" "$(dirname "$schema_dest")" "$(dirname "$desktop_dest")" \
  "$HOME/.config/systemd/user"
# Stop any running copy first: cp cannot overwrite a running executable.
systemctl --user stop aurora-budgie-daemon.service 2>/dev/null || true
pkill -x budgie-daemon || true
sleep 1
cp "$build_dir/src/daemon/budgie-daemon" "$bin_dest"
cp "$build_dir/subprojects/gvc/libgvc.so" "$lib_dir/libgvc.so"
cp "$src_dir/src/daemon/org.buddiesofbudgie.budgie-daemon.gschema.xml" "$schema_dest"
glib-compile-schemas "$HOME/.local/share/glib-2.0/schemas"

# Desktop override: keep the nocapsosd preload from install.sh there, add the
# local libgvc path and point Exec at the patched daemon. Hidden=true stops
# the session autostarting a second copy; the systemd user service below
# owns the daemon instead (a manually launched daemon dies with the cgroup
# that launched it, taking swayidle and the wallpaper with it).
{
  echo "[Desktop Entry]"
  echo "Type=Application"
  echo "Name=Budgie Background Services"
  echo "Exec=env LD_PRELOAD=$HOME/.local/lib/nocapsosd.so LD_LIBRARY_PATH=$lib_dir $bin_dest"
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
  echo "ExecStart=$HOME/.local/bin/aurora-budgie-daemon-launch.sh"
  echo "Environment=LD_PRELOAD=$HOME/.local/lib/nocapsosd.so"
  echo "Environment=LD_LIBRARY_PATH=$lib_dir"
  echo "Environment=XDG_SESSION_TYPE=wayland"
  echo "Restart=always"
  echo "RestartSec=2"
  echo ""
  echo "[Install]"
  echo "WantedBy=default.target"
} > "$HOME/.config/systemd/user/aurora-budgie-daemon.service"

gsettings set org.buddiesofbudgie.budgie-daemon show-osd false

cp "$(dirname "${BASH_SOURCE[0]}")/aurora-budgie-daemon-launch.sh" \
  "$HOME/.local/bin/aurora-budgie-daemon-launch.sh"
chmod +x "$HOME/.local/bin/aurora-budgie-daemon-launch.sh"

systemctl --user daemon-reload
systemctl --user reset-failed aurora-budgie-daemon.service || true
systemctl --user enable --now aurora-budgie-daemon.service

echo "Patched daemon installed as aurora-budgie-daemon.service, show-osd=false set."
systemctl --user --no-pager status aurora-budgie-daemon.service | head -n 6
