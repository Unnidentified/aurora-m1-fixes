#!/bin/bash
# Roll back the experimental labwc PR #3227 (swipe binds) build.
# Safe to run from any terminal (including a GNOME session if Budgie fails
# to start). Takes effect at next login; the running session is unaffected.
set -e
sudo rm -f /usr/local/bin/labwc
if [ -f /usr/share/budgie-desktop/labwc/rc.xml.aurora-backup ]; then
    sudo cp -a /usr/share/budgie-desktop/labwc/rc.xml.aurora-backup \
        /usr/share/budgie-desktop/labwc/rc.xml
fi
pkill -f aurora-swipe-binds 2>/dev/null || true
sed -i '\|aurora-swipe-binds|d' \
    "$HOME/.config/budgie-desktop/labwc/autostart"
python3 - <<'PYEOF'
import os, re
path = os.path.expanduser("~/.config/budgie-desktop/labwc/rc.xml")
text = open(path).read()
text = re.sub(
    r'\s*<mousebind[^>]*action="swipe"[^>]*>.*?</mousebind>',
    "",
    text,
    flags=re.S,
)
open(path, "w").write(text)
print("removed swipe mousebinds from live rc.xml")
PYEOF
echo "Stock labwc restored for next login (/usr/bin/labwc)."
