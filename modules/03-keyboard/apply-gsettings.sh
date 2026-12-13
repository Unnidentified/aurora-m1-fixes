#!/usr/bin/env bash
# Module 03 fragment: British layout, macOS repeat timing, Apple symbols.
set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

gsettings set org.gnome.desktop.input-sources sources "[('xkb', 'gb')]"
gsettings set org.gnome.desktop.peripherals.keyboard delay 500
gsettings set org.gnome.desktop.peripherals.keyboard repeat-interval 83

# Apple British symbols (stock xkb gb is IBM UK: Shift+2 is a quote there).
# libxkbcommon finds ~/.config/xkb/symbols/gb before the system file.
mkdir -p "$HOME/.config/xkb/symbols"
cp "$repo_dir/modules/03-keyboard/files/gb" "$HOME/.config/xkb/symbols/gb"
