#!/usr/bin/env python3
"""Keep macOS-style key repeat in labwc rc.xml.

labwc reads repeatRate/repeatDelay from rc.xml <keyboard>, but the
Budgie labwc-bridge regenerates rc.xml from its own template and drops
elements it does not manage, and it does not sync the GNOME keyboard
repeat settings at all. This watcher re-inserts repeatRate (from
org.gnome.desktop.peripherals.keyboard repeat-interval) and
repeatDelay (from delay) after every bridge rewrite, then asks labwc
to re-read its config with `labwc -r`, the same call the bridge uses.

Values on this machine: delay 500ms, repeat-interval 83ms (macOS
defaults: 500ms initial, about 83ms repeat), giving repeatRate 12.
"""

import os
import subprocess
import sys
import time

RC_XML = os.path.expanduser("~/.config/budgie-desktop/labwc/rc.xml")
POLL_INTERVAL = 0.5


def log(message):
    print(f"aurora-repeat-watcher: {message}", file=sys.stderr, flush=True)


def gsettings_uint(key):
    result = subprocess.run(
        ["gsettings", "get", "org.gnome.desktop.peripherals.keyboard", key],
        capture_output=True,
        text=True,
        timeout=10,
    )
    return int(result.stdout.strip().split()[-1])


def desired_lines():
    interval = gsettings_uint("repeat-interval") or 83
    delay = gsettings_uint("delay") or 500
    rate = max(1, round(1000 / interval))
    return rate, delay


def ensure_repeat():
    try:
        with open(RC_XML, "r", encoding="utf-8") as handle:
            lines = handle.read().splitlines()
    except OSError as error:
        log(f"cannot read rc.xml: {error}")
        return

    if any("<repeatRate>" in line for line in lines):
        return

    rate, delay = desired_lines()
    insert_at = None
    indent = "\t\t"
    for index, line in enumerate(lines):
        if "<keyboard>" in line:
            insert_at = index + 1
            indent = line[: len(line) - len(line.lstrip())] + "\t"
        if insert_at is not None and "<numlock>" in line:
            insert_at = index + 1
            indent = line[: len(line) - len(line.lstrip())]
            break
    if insert_at is None:
        log("no <keyboard> section in rc.xml, skipping")
        return

    lines[insert_at:insert_at] = [
        f"{indent}<repeatRate>{rate}</repeatRate>",
        f"{indent}<repeatDelay>{delay}</repeatDelay>",
    ]
    tmp = RC_XML + ".tmp"
    with open(tmp, "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")
    os.replace(tmp, RC_XML)
    rc = subprocess.call(["labwc", "-r"])
    log(f"inserted repeatRate {rate}, repeatDelay {delay}, labwc -r rc={rc}")


def main():
    log("watching rc.xml for repeatRate/repeatDelay")
    while True:
        ensure_repeat()
        time.sleep(POLL_INTERVAL)


if __name__ == "__main__":
    main()
