# 03 Keyboard [Budgie Fallback + Shared XKB Layout]

British Apple XKB layout (shared via `~/.config/xkb/symbols/gb`) plus Budgie/labwc key repeat watcher, no Caps Lock popup, and Cmd+C/V paste (`aurora-cmd-clipboard` for labwc; GNOME uses `modules/11-gnome-parity/aurora-cmd-clipboard@aurorasilicon.org`).

## Install

```sh
bash modules/03-keyboard/apply-gsettings.sh
bash modules/03-keyboard/repeat/install.sh
bash modules/03-keyboard/nocapsosd/install.sh
bash modules/03-keyboard/cmdclipboard/install.sh
```

Order note: run `nocapsosd` before module 07 when installing both. If module 07 is already installed, `nocapsosd/install.sh` preserves `Hidden=true` in the desktop entry and restarts `aurora-budgie-daemon.service`.

- `repeat/install.sh`: installs `aurora-repeat-watcher.service` to keep `repeatRate` / `repeatDelay` in `rc.xml` across bridge rewrites.
- `cmdclipboard/install.sh`: installs `gcc`, `wayland-devel`, `wtype`, and `wl-clipboard` if missing, builds `aurora-focused-app`, installs `aurora-cmd-clipboard.py`, frees `Super+C` from `clear-notifications`, and registers `<Super>v` and `<Super>c` via Gio.

## Depends on

- Module 01 (`labwc-bridge` syncs the binds and layout into `labwc`).

## Turn off

Each part is separate: skip `repeat/install.sh` for stock repeat, skip `nocapsosd/install.sh` to get the Caps Lock popup back, skip `cmdclipboard/install.sh` to lose `Super+C` / `Super+V` copy and paste.

## Check

- Shift+2 types `@`. Shift+3 types the pound sign. The key left of 1 types the section sign.
- Hold a letter: repeat starts after about half a second, then ticks about 12 times per second.
- Caps Lock shows no popup.
- Cmd+C copies and Cmd+V pastes in normal apps and in the terminal (text appears, nothing runs).
