#!/usr/bin/env python3
"""Keep Super+Shift+3/4 on Linshot, not grim.

Old unmanaged grim/slurp keybinds for W-S-3/W-S-4 sit in rc.xml ahead of
the bridge-managed Linshot custom binds, so labwc executes grim first.
The bridge also rewrites rc.xml from its in-memory tree, so deleting
the grim blocks by hand does not stick. This watcher removes any
un-bridged W-S-3/W-S-4 keybind after every bridge rewrite and reloads
labwc, the same pattern as the swipe-bind and repeat-rate watchers.
"""

import os
import re
import subprocess
import sys
import time

RC_XML = os.path.expanduser("~/.config/budgie-desktop/labwc/rc.xml")
POLL_INTERVAL = 0.5
# Match any un-bridged W-S-3 / W-S-4 keybind (bridge-managed ones carry bridge="custom...").
GRIM_BIND = re.compile(
    r'\s*<keybind\s+(?!bridge=)key="W-S-[34]"[^>]*>.*?</keybind>',
    re.S,
)


def log(message):
    print(f"aurora-screenshot-binds: {message}", file=sys.stderr, flush=True)


def ensure_linshot_binds():
    try:
        with open(RC_XML, "r", encoding="utf-8") as handle:
            content = handle.read()
    except OSError as error:
        log(f"cannot read rc.xml: {error}")
        return

    cleaned, removed = GRIM_BIND.subn("", content)
    if removed:
        tmp = RC_XML + ".tmp"
        with open(tmp, "w", encoding="utf-8") as handle:
            handle.write(cleaned)
        os.replace(tmp, RC_XML)
        rc = subprocess.call(["labwc", "-r"])
        log(f"removed {removed} grim bind(s), labwc -r rc={rc}")


def main():
    log("watching rc.xml for grim screenshot binds")
    while True:
        ensure_linshot_binds()
        time.sleep(POLL_INTERVAL)


if __name__ == "__main__":
    main()
