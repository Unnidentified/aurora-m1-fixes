#!/usr/bin/env bash
# Module 04 fragment: touchpad feel (bridged into labwc by labwc-bridge).
set -euo pipefail

gsettings set org.gnome.desktop.peripherals.touchpad accel-profile 'adaptive'
gsettings set org.gnome.desktop.peripherals.touchpad disable-while-typing true
gsettings set org.gnome.desktop.peripherals.touchpad speed 0.1
gsettings set org.gnome.desktop.peripherals.touchpad natural-scroll true
gsettings set org.gnome.desktop.peripherals.touchpad tap-to-click true
