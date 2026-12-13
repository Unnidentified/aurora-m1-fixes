#!/usr/bin/env bash
# Make taskbar icons use the same Gruvbox-Mono artwork as the Budgie menu.
#
# The theme ships two artwork families per app: the 16/22/24 dirs use the
# beige outline set (what the menu shows at 24px), while 32/48/scalable use
# a dark-plate set (what the taskbar shows at 32px). Copying the 24px file
# over the larger dirs makes every surface render the menu artwork; SVGs
# stay crisp at any size. Re-run after Gruvbox-Mono theme updates.
set -euo pipefail

theme_dir="${XDG_DATA_HOME:-$HOME/.local/share}/icons/Gruvbox-Mono"
if [ ! -d "$theme_dir" ]; then
  echo "Gruvbox-Mono theme not found in $theme_dir" >&2
  exit 1
fi

# Pinned taskbar launchers (T3 uses an absolute-path PNG icon, excluded).
apps=(
  brave-origin-nightly
  org.gnome.Nautilus
  org.localsend.localsend_app
  org.gnome.TextEditor
  org.gnome.Ptyxis
  org.gnome.Settings
)

for app in "${apps[@]}"; do
  for ctx in categories apps; do
    src="$theme_dir/$ctx/24/$app.svg"
    if [ ! -f "$src" ]; then
      continue
    fi
    for sz in 32 32@2x 48 48@2x scalable scalable@2x; do
      dst="$theme_dir/$ctx/$sz/$app.svg"
      if [ -f "$dst" ] || [ -L "$dst" ]; then
        rm -f "$dst"
        cp "$src" "$dst"
        echo "synced $ctx/$sz/$app.svg"
      fi
    done
  done
done

gtk-update-icon-cache -f "$theme_dir"
echo "Icon artwork synced. Restart budgie-panel (or log in again) to apply."
