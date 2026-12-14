#!/usr/bin/env bash
# Shared Gruvbox-Mono T3 Code icon installer (used by both GNOME and Budgie).
set -euo pipefail

mod_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
svg_src="$mod_dir/icons/t3code.svg"
theme_dir="$HOME/.local/share/icons/Gruvbox-Mono"

if [ -f "$svg_src" ] && [ -d "$theme_dir" ]; then
  for sub in 16 scalable; do
    apps_dir="$theme_dir/apps/$sub"
    [ -d "$apps_dir" ] || continue
    cp "$svg_src" "$apps_dir/t3code.svg"
    ln -sf t3code.svg "$apps_dir/com.t3tools.T3Code.svg"
    ln -sf t3code.svg "$apps_dir/com.t3tools.t3code.svg"
  done
  if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -f "$theme_dir"
  fi
  echo "==> Installed Gruvbox-Mono T3 Code icon into $theme_dir"
fi

python3 - <<'PY'
import os

apps = os.path.expanduser("~/.local/share/applications")
for fname, need_wmclass in (
    ("t3code.desktop", True),
    ("com.t3tools.T3Code.desktop", False),
):
    path = os.path.join(apps, fname)
    if not os.path.exists(path):
        continue
    with open(path, "r", encoding="utf-8") as handle:
        lines = handle.read().splitlines()
    out = []
    saw_icon = False
    saw_wm = False
    for line in lines:
        if line.startswith("Icon="):
            out.append("Icon=t3code")
            saw_icon = True
        else:
            if line.startswith("StartupWMClass="):
                saw_wm = True
            out.append(line)
    if not saw_icon:
        out.append("Icon=t3code")
    if need_wmclass and not saw_wm:
        out.append("StartupWMClass=com.t3tools.T3Code")
    with open(path, "w", encoding="utf-8") as handle:
        handle.write("\n".join(out) + "\n")
    print(f"==> Updated {path} to use Icon=t3code")
PY

if command -v update-desktop-database >/dev/null 2>&1; then
  update-desktop-database "$HOME/.local/share/applications" >/dev/null 2>&1 || true
fi
