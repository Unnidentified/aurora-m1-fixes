#!/usr/bin/env bash
# Apply desktop, display text scaling, touchpad, and macOS-style shortcut settings.
set -euo pipefail

# Appearance & text scaling (3476x2256 @ 2x -> 1.046 gives ~9% smaller text than native 3024x1964)
gsettings set org.gnome.desktop.interface icon-theme 'Gruvbox-Mono'
gsettings set org.gnome.desktop.interface gtk-theme 'Pocillo-dark'
gsettings set org.gnome.desktop.interface font-name 'Adwaita Sans 11'
gsettings set org.gnome.desktop.interface text-scaling-factor 1.046

# Keyboard parity with macOS: British layout, 500ms initial repeat delay
# then about 83ms repeat (12/s). labwc reads repeat from rc.xml instead;
# budgie/keyboardrepeat keeps it inserted across bridge rewrites.
gsettings set org.gnome.desktop.input-sources sources "[('xkb', 'gb')]"
# Apple British symbols (stock xkb gb is IBM UK: Shift+2 is a quote there).
# libxkbcommon finds ~/.config/xkb/symbols/gb before the system file.
mkdir -p "$HOME/.config/xkb/symbols"
cp "$(dirname "${BASH_SOURCE[0]}")/../budgie/keyboard/gb" "$HOME/.config/xkb/symbols/gb"
gsettings set org.gnome.desktop.peripherals.keyboard delay 500
gsettings set org.gnome.desktop.peripherals.keyboard repeat-interval 83

# Touchpad
gsettings set org.gnome.desktop.peripherals.touchpad accel-profile 'adaptive'
gsettings set org.gnome.desktop.peripherals.touchpad disable-while-typing true
gsettings set org.gnome.desktop.peripherals.touchpad speed 0.1

# macOS-style window management shortcuts (Super = Cmd)
gsettings set org.gnome.desktop.wm.keybindings close "['<Alt>F4', '<Super>w', '<Super>q']"
gsettings set org.gnome.desktop.wm.keybindings minimize "['<Super>h', '<Super>m']"
gsettings set org.gnome.desktop.wm.keybindings switch-applications "['<Super>Tab', '<Alt>Tab']"
gsettings set org.gnome.desktop.wm.keybindings switch-windows "['<Super>grave']"

echo "Applied gsettings."
