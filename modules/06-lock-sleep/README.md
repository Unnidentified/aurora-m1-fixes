# 06 Lock and Sleep [Budgie Fallback Only]

Lid close suspends and locks. Idle dim, screen off, lock, and suspend come back.

## Why this module exists

Budgie's screenlock silently disables itself when the `dbus-send` program is missing (journal line: `dbus-send is not found for screenlocking`). Aurora does not ship it. Without it there is no swayidle, so no idle lock and no lock on lid close. Suspend itself is logind and always worked.

## Install

```sh
bash modules/06-lock-sleep/install.sh
```

This installs `dbus-send` user-locally from Fedora packages (binary plus matching libdbus, wrapper script). System alternative: `sudo dnf install dbus-tools`.

Then restart the daemon so it sees the new program:

```sh
systemctl --user restart aurora-budgie-daemon.service   # module 07
# or, without module 07: kill $(pgrep -x budgie-daemon) and log in again
```

## Depends on

- Module 01. Swayidle is spawned by budgie-daemon: stock daemon works, module 07 daemon also provides it (plus the OSD toggle).

## Turn off

Delete `~/.local/bin/dbus-send`. Lock hooks disappear with the next daemon start.

## Check

- `pgrep -a swayidle` shows a running swayidle with before-sleep gtklock.
- Close the lid for 15 seconds: machine suspends, wake shows the lock prompt.
- Leave the machine idle: screen dims at 30s, powers off and locks at 5 minutes (gsd idle-delay), suspends at 15 minutes.
