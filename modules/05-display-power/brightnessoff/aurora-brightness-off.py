#!/usr/bin/env python3
"""Turn the panel truly off at brightness 0, back on above 0.

The apple-panel-bl backlight driver maps brightness 0 to DAC 0, which
the DCP firmware clamps to a minimum iDAC glow instead of switching
the panel off (see Asahi dcp_backlight.c calculate_dac). Panel
blanking belongs to the output power path, so this watcher uses
org.gnome.Mutter.DisplayConfig PowerSaveMode to put the eDP output
to sleep when brightness reaches 0 and wake it above 0.
"""

import subprocess
import sys
import time

BRIGHTNESS_PATH = "/sys/class/backlight/apple-panel-bl/brightness"
POLL_INTERVAL = 0.2
MUTTER_BUS = "org.gnome.Mutter.DisplayConfig"
MUTTER_PATH = "/org/gnome/Mutter/DisplayConfig"


def log(message):
    print(f"aurora-brightness-off: {message}", file=sys.stderr, flush=True)


def get_mutter_power_save_mode():
    try:
        result = subprocess.run(
            [
                "gdbus",
                "call",
                "--session",
                "--dest",
                MUTTER_BUS,
                "--object-path",
                MUTTER_PATH,
                "--method",
                "org.freedesktop.DBus.Properties.Get",
                MUTTER_BUS,
                "PowerSaveMode",
            ],
            capture_output=True,
            text=True,
            timeout=5,
        )
    except (OSError, subprocess.TimeoutExpired):
        return None
    if result.returncode != 0:
        return None
    out = result.stdout.strip()
    if "(<0>,)" in out:
        return 0
    if "(<1>,)" in out or "(<2>,)" in out or "(<3>,)" in out:
        return 1
    return None


def set_mutter_power_save(power_on):
    mode = "<int32 0>" if power_on else "<int32 1>"
    try:
        result = subprocess.run(
            [
                "gdbus",
                "call",
                "--session",
                "--dest",
                MUTTER_BUS,
                "--object-path",
                MUTTER_PATH,
                "--method",
                "org.freedesktop.DBus.Properties.Set",
                MUTTER_BUS,
                "PowerSaveMode",
                mode,
            ],
            capture_output=True,
            text=True,
            timeout=10,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        log(f"Mutter PowerSaveMode={mode} failed: {error}")
        return False
    if result.returncode != 0:
        log(f"Mutter PowerSaveMode={mode} failed: {result.stderr.strip()}")
        return False
    return True


def main():
    off_by_us = False
    log("watching brightness via Mutter PowerSaveMode")

    while True:
        try:
            with open(BRIGHTNESS_PATH) as handle:
                brightness = int(handle.read().strip())
        except (OSError, ValueError) as error:
            log(f"cannot read brightness: {error}")
            time.sleep(1)
            continue

        if brightness == 0:
            need_off = not off_by_us
            if not need_off:
                # Re-assert if Mutter reset PowerSaveMode on key release while still at 0.
                mode = get_mutter_power_save_mode()
                if mode == 0:
                    need_off = True
            if need_off:
                if set_mutter_power_save(False):
                    if not off_by_us:
                        log("brightness 0, Mutter eDP power off")
                    off_by_us = True
        elif brightness > 0 and off_by_us:
            if set_mutter_power_save(True):
                off_by_us = False
                log(f"brightness {brightness}, Mutter eDP power on")

        time.sleep(POLL_INTERVAL)


if __name__ == "__main__":
    main()
