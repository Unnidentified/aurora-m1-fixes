#!/usr/bin/env python3
"""Make Super+V paste like macOS Cmd+V, in apps and in terminals.

labwc binds Super+V to this script (see install.sh dconf binds). The
script asks aurora-focused-app which window is focused: terminal
windows get bracketed-paste insertion, every other window gets Ctrl+V.
Synthetic keys are sent with wtype (Wayland virtual keyboard).

Usage: aurora-cmd-clipboard.py paste|copy|cut
Only paste is bound by default: Super+C is already clear-notifications
in Budgie's wm keybindings, so copy/cut binds are intentionally not
installed. The modes exist for manual use and future opt-in binds.
"""

import os
import subprocess
import sys
import time

LOG_PATH = os.path.expanduser("~/.cache/aurora-cmd-clipboard.log")


def log(message):
    try:
        os.makedirs(os.path.dirname(LOG_PATH), exist_ok=True)
        if os.path.exists(LOG_PATH) and os.path.getsize(LOG_PATH) > 65536:
            os.remove(LOG_PATH)
        with open(LOG_PATH, "a", encoding="utf-8") as handle:
            handle.write(f"{time.strftime('%H:%M:%S')} {message}\n")
    except OSError:
        pass


TERMINAL_APP_IDS = {
    "org.gnome.Ptyxis",
    "org.gnome.Terminal",
    "gnome-terminal",
    "io.elementary.terminal",
    "ptyxis",
    "kitty",
    "alacritty",
    "wezterm",
    "foot",
    "ghostty",
    "com.mitchellh.ghostty",
    "xterm",
    "tilix",
    "terminator",
    "konsole",
    "xfce4-terminal",
    "st",
    "terminology",
}

KEYS = {"paste": "v", "copy": "c", "cut": "x"}


def focused_app_id():
    # Absolute path: labwc-spawned children do not have ~/.local/bin in PATH.
    binary = os.path.expanduser("~/.local/bin/aurora-focused-app")
    try:
        result = subprocess.run(
            [binary], capture_output=True, text=True, timeout=5
        )
    except (OSError, subprocess.TimeoutExpired):
        return ""
    return result.stdout.strip()


def send(modifiers, key):
    args = ["wtype"]
    for modifier in modifiers:
        args += ["-M", modifier]
    args += ["-k", key]
    for modifier in reversed(modifiers):
        args += ["-m", modifier]
    subprocess.run(args, timeout=5)


def paste_into_terminal():
    """Insert clipboard text via bracketed paste.

    Synthetic Ctrl+Shift+V does not trigger terminal paste accels here:
    wtype sends every key as keycode 9 on its own mini-keymap, which
    GTK accel matching on the compositor keymap reads as Escape. Typing
    the clipboard between bracketed-paste markers works because plain
    string typing does arrive, and the terminal treats the content as
    one paste (no auto-execute), matching macOS paste semantics.
    """
    try:
        clip = subprocess.run(
            ["wl-paste", "--no-newline"], capture_output=True, timeout=5
        )
    except (OSError, subprocess.TimeoutExpired):
        return
    text = clip.stdout.decode("utf-8", errors="replace")
    log(f"terminal paste wl-paste len={len(text)} rc={clip.returncode}")
    if not text:
        send(["ctrl", "shift"], "v")
        return
    result = subprocess.run(
        ["wtype", "--", "\x1b[200~" + text + "\x1b[201~"], timeout=10
    )
    log(f"terminal paste wtype rc={result.returncode}")


def main():
    if len(sys.argv) != 2 or sys.argv[1] not in KEYS:
        print(__doc__.strip().splitlines()[-1], file=sys.stderr)
        return 2
    action = sys.argv[1]
    key = KEYS[action]

    app_id = focused_app_id()
    log(f"action={action} focused={app_id or '(none)'}")
    if app_id in TERMINAL_APP_IDS:
        if action == "cut":
            return 0  # terminals have no cut; send nothing
        if action == "paste":
            paste_into_terminal()
        else:
            send(["ctrl", "shift"], key)
    else:
        send(["ctrl"], key)
    return 0


if __name__ == "__main__":
    sys.exit(main())
