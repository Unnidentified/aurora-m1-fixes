#!/usr/bin/env bash
# Module 02 fragment: appearance matching the live desktop.
set -euo pipefail

gsettings set org.gnome.desktop.interface icon-theme 'Gruvbox-Mono'
gsettings set org.gnome.desktop.interface gtk-theme 'Pocillo-dark'
gsettings set org.gnome.desktop.interface cursor-theme 'macOS-White'
gsettings set org.gnome.desktop.interface font-name 'Adwaita Sans 11'
gsettings set org.gnome.desktop.interface text-scaling-factor 1.0
