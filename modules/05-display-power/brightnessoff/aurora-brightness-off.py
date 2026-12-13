#!/usr/bin/env python3
"""Turn the panel truly off at brightness 0, back on above 0.

The apple-panel-bl backlight driver maps brightness 0 to DAC 0, which
the DCP firmware clamps to a minimum iDAC glow instead of switching
the panel off (see Asahi dcp_backlight.c calculate_dac). Panel
blanking belongs to the output power path, so this watcher puts the
eDP output to sleep when brightness reaches 0 and wakes it when
brightness goes above 0 again.

Under GNOME Mutter it uses org.gnome.Mutter.DisplayConfig PowerSaveMode;
under labwc/Budgie it uses aurora-dpms (wlr-output-power-management).
Backend detection is dynamic so early boot before XDG_CURRENT_DESKTOP
is exported into systemd --user still resolves correctly.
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
MUTTER_BUS = "org.gnome.Mutter.DisplayConfig"
MUTTER_PATH = "/org/gnome/Mutter/DisplayConfig"


def log(message):
    print(f"aurora-brightness-off: {message}", file=sys.stderr, flush=True)


def ensure_wayland_display():
    if os.environ.get("WAYLAND_DISPLAY"):
        return
    runtime = os.environ.get("XDG_RUNTIME_DIR", f"/run/user/{os.getuid()}")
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


def _systemd_desktop():
    try:
        result = subprocess.run(
            ["systemctl", "--user", "show-environment"],
            capture_output=True,
            text=True,
            timeout=5,
        )
    except (OSError, subprocess.TimeoutExpired):
        return ""
    for line in result.stdout.splitlines():
        if line.startswith("XDG_CURRENT_DESKTOP="):
            return line.split("=", 1)[1]
    return ""


def _mutter_owner_exists():
    try:
        result = subprocess.run(
            [
                "gdbus",
                "call",
                "--session",
                "--dest",
                "org.freedesktop.DBus",
                "--object-path",
                "/org/freedesktop/DBus",
                "--method",
                "org.freedesktop.DBus.NameHasOwner",
                MUTTER_BUS,
            ],
            capture_output=True,
            text=True,
            timeout=5,
        )
    except (OSError, subprocess.TimeoutExpired):
        return False
    return result.returncode == 0 and "(true,)" in result.stdout


def is_gnome():
    """Return True when running under GNOME/Mutter, checking dynamically."""
    if _mutter_owner_exists():
        return True
    desktop = os.environ.get("XDG_CURRENT_DESKTOP", "") or _systemd_desktop()
    return "gnome" in desktop.lower()


def run_dpms(*args):
    ensure_wayland_display()
    binary = DPMS if os.path.exists(DPMS) else shutil.which("aurora-dpms")
    if not binary:
        log("aurora-dpms binary not found, run install.sh")
        return False
    try:
        result = subprocess.run(
            [binary] + list(args), capture_output=True, text=True, timeout=10
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        log(f"aurora-dpms {' '.join(args)} failed: {error}")
        return False
    if result.returncode != 0:
        log(f"aurora-dpms {' '.join(args)} failed: {result.stderr.strip()}")
        return False
    return True


def discover_output():
    ensure_wayland_display()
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


def set_panel_power(power_on, output_name, gnome_mode):
    if gnome_mode:
        return set_mutter_power_save(power_on)
    return run_dpms("on" if power_on else "off", output_name)


def main():
    ensure_wayland_display()
    gnome_mode = is_gnome()
    output_name = "Mutter-eDP" if gnome_mode else discover_output()
    off_by_us = False
    last_detect = time.monotonic()
    log(f"watching brightness, output {output_name} (gnome={gnome_mode})")

    while True:
        now = time.monotonic()
        if now - last_detect >= 5.0:
            detected = is_gnome()
            if detected != gnome_mode:
                gnome_mode = detected
                output_name = "Mutter-eDP" if gnome_mode else discover_output()
                log(f"switched backend, output {output_name} (gnome={gnome_mode})")
            last_detect = now

        try:
            with open(BRIGHTNESS_PATH) as handle:
                brightness = int(handle.read().strip())
        except (OSError, ValueError) as error:
            log(f"cannot read brightness: {error}")
            time.sleep(1)
            continue

        if brightness == 0:
            gnome_mode = is_gnome()
            output_name = "Mutter-eDP" if gnome_mode else output_name
            need_off = not off_by_us
            if not need_off and gnome_mode:
                # Re-assert if Mutter reset PowerSaveMode on key release while still at 0.
                mode = get_mutter_power_save_mode()
                if mode == 0:
                    need_off = True
            if need_off:
                if set_panel_power(False, output_name, gnome_mode):
                    if not off_by_us:
                        log(f"brightness 0, output {output_name} power off")
                    off_by_us = True
        elif brightness > 0 and off_by_us:
            gnome_mode = is_gnome()
            output_name = "Mutter-eDP" if gnome_mode else output_name
            if set_panel_power(True, output_name, gnome_mode):
                off_by_us = False
                log(f"brightness {brightness}, output {output_name} power on")

        time.sleep(POLL_INTERVAL)


if __name__ == "__main__":
    main()
