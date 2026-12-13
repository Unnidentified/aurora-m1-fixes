#!/usr/bin/env bash
# Roll back the experimental labwc PR #3227 (swipe binds) build.
# Safe to run from any terminal (including a GNOME session if Budgie fails
# to start). Takes effect at next login; the running session is unaffected.
set -euo pipefail

sudo rm -f /usr/local/bin/labwc
if [ -f /usr/share/budgie-desktop/labwc/rc.xml.aurora-backup ]; then
  sudo cp -a /usr/share/budgie-desktop/labwc/rc.xml.aurora-backup \
    /usr/share/budgie-desktop/labwc/rc.xml
fi
pkill -f aurora-swipe-binds 2>/dev/null || true
autostart="$HOME/.config/budgie-desktop/labwc/autostart"
if [ -f "$autostart" ]; then
  sed -i '/aurora-swipe-binds/d' "$autostart"
fi
rc_xml="$HOME/.config/budgie-desktop/labwc/rc.xml"
if [ -f "$rc_xml" ]; then
  python3 - "$rc_xml" <<'PYEOF'
import os, re, sys
path = sys.argv[1]
text = open(path, encoding="utf-8").read()
text = re.sub(
    r'\s*<mousebind[^>]*action="swipe"[^>]*>.*?</mousebind>',
    "",
    text,
    flags=re.S,
)
tmp = path + ".tmp"
with open(tmp, "w", encoding="utf-8") as handle:
    handle.write(text)
os.replace(tmp, path)
print("removed swipe mousebinds from live rc.xml")
PYEOF
fi
echo "Stock labwc restored for next login (/usr/bin/labwc)."
