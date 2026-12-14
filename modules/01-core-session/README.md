# 01 Core Session [Budgie Fallback Only]

Budgie on labwc, patched icons, display mode, notch margin watcher, swipe gestures, and all Budgie settings. GNOME parity lives separately in `modules/11-gnome-parity/`.

## Install

Run `bash modules/01-core-session/install.sh` from a GNOME terminal. It automates all steps below:

1. Install Budgie packages and build dependencies (`git`, `meson`, `ninja-build`, `gcc`, `vala`, `dnf builddep budgie-desktop labwc`).
2. Build and install the icon-tasklist patches (`0001` to `0003` in `patches/`) against `budgie-desktop` `v10.10.4`.
3. Build the custom `labwc` 0.20.3 with PR #3227 (3-finger swipes) and install `/usr/local/bin/aurora-swipe-binds` and `/usr/local/bin/aurora-notch-margin`.
4. Copy `display-config-shim.toml`, restore `dconf-settings.ini` (adapting `/home/gefaaass/` paths to `$HOME`), and restore `labwc-config/` from `$BACKUP_DIR/01-core-session/` (or write a minimal `autostart` if absent).
5. Apply the `Super` window shortcut fragment (`apply-gsettings.sh`).

Then log out, pick **Budgie Desktop** at the login screen, and log in before running modules 02 to 10.

Rollback for `labwc`: `modules/01-core-session/labwc/rollback.sh`.

## Depends on

- Module 00 only.

## Turn off

Skip this module only if you do not want Budgie. Rollback: `sudo dnf reinstall -y budgie-desktop`, delete `/usr/local/bin/labwc`, `/usr/local/bin/aurora-swipe-binds`, `/usr/local/bin/aurora-notch-margin`.

## Check

- Login screen offers Budgie Desktop and it opens.
- Troubleshooting: if the panel and wallpaper stop updating and the journal shows repeated `Timeout was reached` lines from `budgie-panel` every 25 seconds, check `gvfsd-metadata` CPU (`ps aux | grep gvfsd-metadata`). That daemon can wedge spinning at high CPU and blocks every app asking for file metadata. Fix: `kill -9 <pid>`; systemd restarts a fresh copy within seconds and the panel recovers on its next cycle.
- Screen is `3476x2256` at 120 Hz, scale 2.0 (`wlr-randr`), and maximized windows stop below the notch (`aurora-notch-margin` keeps `top="43"` in `rc.xml`).
- Taskbar icons are sharp (not blurry) and stay beige after a theme flip.
- 3-finger swipe left/right changes workspace.
