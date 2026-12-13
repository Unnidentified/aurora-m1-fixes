#!/usr/bin/env bash
# Install macOS-style Super+V paste and Super+C copy (apps + terminal) via
# labwc-bridge custom keybindings. Installs wtype/wl-clipboard/wayland build
# deps if missing, builds aurora-focused-app, and installs the clipboard helper.
set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
src_dir="$repo_dir/modules/03-keyboard/cmdclipboard"

missing_pkgs=()
command -v gcc >/dev/null || missing_pkgs+=(gcc)
command -v wayland-scanner >/dev/null || pkg-config --exists wayland-client || missing_pkgs+=(wayland-devel)
command -v wtype >/dev/null || missing_pkgs+=(wtype)
command -v wl-paste >/dev/null || missing_pkgs+=(wl-clipboard)
if [ "${#missing_pkgs[@]}" -gt 0 ]; then
  sudo dnf install -y "${missing_pkgs[@]}"
fi

build_dir="$(mktemp -d)"
trap 'rm -rf "$build_dir"' EXIT

wayland-scanner client-header \
  "$src_dir/wlr-foreign-toplevel-management-unstable-v1.xml" \
  "$build_dir/wlr-foreign-toplevel-management-unstable-v1-client-protocol.h"
wayland-scanner private-code \
  "$src_dir/wlr-foreign-toplevel-management-unstable-v1.xml" \
  "$build_dir/wlr-foreign-toplevel-management-unstable-v1-protocol.c"
read -r -a pkg_flags <<< "$(pkg-config --cflags --libs wayland-client)"
gcc -O2 -Wall -Wextra \
  -I"$build_dir" \
  "$src_dir/aurora-focused-app.c" \
  "$build_dir/wlr-foreign-toplevel-management-unstable-v1-protocol.c" \
  "${pkg_flags[@]}" \
  -o "$build_dir/aurora-focused-app"

mkdir -p "$HOME/.local/bin"
cp "$build_dir/aurora-focused-app" "$HOME/.local/bin/aurora-focused-app"
cp "$src_dir/aurora-cmd-clipboard.py" "$HOME/.local/bin/aurora-cmd-clipboard.py"
chmod +x "$HOME/.local/bin/aurora-cmd-clipboard.py"

# Free Super+C from Budgie's clear-notifications bind so Cmd+C copy can use it.
gsettings set com.solus-project.budgie-wm clear-notifications "[]"

# The bridge expects full paths in custom-keybindings (it derives the
# bridge id from the second-to-last path segment); short names crash it.
python3 - "$HOME" <<'PYEOF'
import sys

import gi

gi.require_version("Gio", "2.0")
from gi.repository import Gio

home = sys.argv[1]
base = "/org/buddiesofbudgie/settings-daemon/plugins/media-keys/custom-keybindings"
mk = Gio.Settings.new("org.buddiesofbudgie.settings-daemon.plugins.media-keys")
paths = mk.get_strv("custom-keybindings")

def ensure(slot, name, binding, command):
    path = f"{base}/{slot}/"
    settings = Gio.Settings.new_with_path(
        "org.buddiesofbudgie.settings-daemon.plugins.media-keys.custom-keybinding",
        path,
    )
    settings.set_string("name", name)
    settings.set_string("binding", binding)
    settings.set_string("command", command)
    if not any(p.rstrip("/").endswith(f"/{slot}") for p in paths):
        paths.append(path)

ensure("custom2", "Cmd+V paste (macOS)", "<Super>v",
       f"{home}/.local/bin/aurora-cmd-clipboard.py paste")
ensure("custom3", "Cmd+C copy (macOS)", "<Super>c",
       f"{home}/.local/bin/aurora-cmd-clipboard.py copy")
mk.set_strv("custom-keybindings", paths)
PYEOF

echo "Super+V paste and Super+C copy installed. The labwc bridge picks them up automatically."
echo "Test: focus any app or terminal and press Super+C / Super+V."
