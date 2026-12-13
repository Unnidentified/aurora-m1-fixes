#!/usr/bin/env python3
"""Turn the panel truly off at brightness 0, back on above 0.

The apple-panel-bl backlight driver maps brightness 0 to DAC 0, which
the DCP firmware clamps to a minimum iDAC glow instead of switching
the panel off (see Asahi dcp_backlight.c calculate_dac). Panel
blanking belongs to the output power path, so this watcher puts the
eDP output to sleep with aurora-dpms (wlr-output-power-management, a
plain power toggle with no modeset) when brightness reaches 0 and
wakes it when brightness goes above 0 again.

Machine-specific to this MacBook Pro (J314s, apple-panel-bl, eDP-1).
Runs as a user service; see aurora-brightness-off.service and
aurora-dpms.c in this directory.
"""

import glob
import os
import shutil
import socket
import subprocess
import sys
import time

BRIGHTNESS_PATH = "/sys/class/backlight/apple-panel-bl/brightness"
POLL_INTERVAL = 0.2
DPMS = os.path.expanduser("~/.local/bin/aurora-dpms")


def log(message):
    print(f"aurora-brightness-off: {message}", file=sys.stderr, flush=True)


def ensure_wayland_display():
    if os.environ.get("WAYLAND_DISPLAY"):
        return
    runtime = os.environ.get("XDG_RUNTIME_DIR", "/run/user/1000")
    for candidate in sorted(glob.glob(os.path.join(runtime, "wayland-*"))):
        if candidate.endswith(".lock"):
            continue
        try:
            with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as sock:
                sock.connect(candidate)
        except OSError:
            continue
        os.environ["WAYLAND_DISPLAY"] = os.path.basename(candidate)
        log(f"using WAYLAND_DISPLAY={os.environ['WAYLAND_DISPLAY']}")
        return


def run_dpms(*args):
    binary = DPMS if os.path.exists(DPMS) else shutil.which("aurora-dpms")
    if not binary:
        log("aurora-dpms binary not found, run install.sh")
        return False
    result = subprocess.run(
        [binary] + list(args), capture_output=True, text=True, timeout=10
    )
    if result.returncode != 0:
        log(f"aurora-dpms {' '.join(args)} failed: {result.stderr.strip()}")
        return False
    return True


def discover_output():
    binary = DPMS if os.path.exists(DPMS) else shutil.which("aurora-dpms")
    if not binary:
        return "eDP-1"
    try:
        result = subprocess.run(
            [binary, "get"], capture_output=True, text=True, timeout=10
        )
    except (OSError, subprocess.TimeoutExpired):
        return "eDP-1"
    for line in result.stdout.splitlines():
        name = line.split(" ", 1)[0]
        if name.startswith("eDP"):
            return name
    return "eDP-1"


def is_gnome():
    return "gnome" in os.environ.get("XDG_CURRENT_DESKTOP", "").lower()


def set_panel_power(power_on, output_name):
    if is_gnome():
        mode = "<int32 0>" if power_on else "<int32 1>"
        result = subprocess.run(
            [
                "gdbus",
                "call",
                "--session",
                "--dest",
                "org.gnome.Mutter.DisplayConfig",
                "--object-path",
                "/org/gnome/Mutter/DisplayConfig",
                "--method",
                "org.freedesktop.DBus.Properties.Set",
                "org.gnome.Mutter.DisplayConfig",
                "PowerSaveMode",
                mode,
            ],
            capture_output=True,
            text=True,
            timeout=10,
        )
        if result.returncode != 0:
            log(f"Mutter PowerSaveMode={mode} failed: {result.stderr.strip()}")
            return False
        return True
    return run_dpms("on" if power_on else "off", output_name)


def main():
    ensure_wayland_display()
    output_name = "Mutter-eDP" if is_gnome() else discover_output()
    # Start from the compositor's current power state if we can read it.
    off_by_us = False
    log(f"watching brightness, output {output_name}")

    while True:
        try:
            with open(BRIGHTNESS_PATH) as handle:
                brightness = int(handle.read().strip())
        except (OSError, ValueError) as error:
            log(f"cannot read brightness: {error}")
            time.sleep(1)
            continue

        if brightness == 0 and not off_by_us:
            if set_panel_power(False, output_name):
                off_by_us = True
                log(f"brightness 0, output {output_name} power off")
        elif brightness > 0 and off_by_us:
            if set_panel_power(True, output_name):
                off_by_us = False
                log(f"brightness {brightness}, output {output_name} power on")

        time.sleep(POLL_INTERVAL)


if __name__ == "__main__":
    main()
