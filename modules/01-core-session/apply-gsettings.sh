#!/usr/bin/env bash
# Module 01 fragment: macOS-style Super window shortcuts (Super = Cmd).
set -euo pipefail

gsettings set org.gnome.desktop.wm.keybindings close "['<Alt>F4', '<Super>w', '<Super>q']"
gsettings set org.gnome.desktop.wm.keybindings minimize "['<Super>h', '<Super>m']"
gsettings set org.gnome.desktop.wm.keybindings switch-applications "['<Super>Tab', '<Alt>Tab']"
gsettings set org.gnome.desktop.wm.keybindings switch-windows "['<Super>grave']"
