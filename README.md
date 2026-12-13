# aurora-m1-fixes

[![CI](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/ci.yml/badge.svg)](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/ci.yml)
[![Release](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/release.yml/badge.svg)](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/release.yml)

Everything needed to rebuild this exact setup from zero: **Aurora Fedora Remix 45, Budgie 10.10.4 on labwc, 14 inch MacBook Pro M1 Pro (`J314s`)**.

The repo holds the steps, scripts, and custom source code. The backup zip holds the machine-specific payloads those steps need. Folder names match 1 to 1: every folder in `modules/` here has the same name in the zip. A fresh agent with only this repo link and the downloaded backup folder can rebuild the machine by following [GUIDE-INSTALL.md](GUIDE-INSTALL.md).

## Screenshots

![GNOME 1:1 desktop parity with Budgie](docs/screenshots/gnome-desktop.png)

![Desktop taskbar with Gruvbox-Mono icons](docs/screenshots/desktop.png)

![Budgie menu with matching Gruvbox-Mono icons](docs/screenshots/menu.png)

Wallpaper: [docs/screenshots/wallpaper.jpg](docs/screenshots/wallpaper.jpg)

## Modules

Each module is independent. Install all, or skip any. If a module needs another, its README says so at the top.

| Module | What it does | Needs |
| --- | --- | --- |
| `00-base-install` | Exact Aurora installer path (GNOME base, then Budgie) | Nothing |
| `01-core-session` | Budgie on labwc, icon patches, custom labwc swipes, notch margin, display mode, settings | 00 |
| `02-appearance` | Dark theme, Gruvbox icons synced to menu art, cursors, wallpaper, GDM look | 00 |
| `03-keyboard` | British Apple layout, repeat speed, no Caps popup, Cmd+V paste | 01 |
| `04-touchpad` | macOS-feel trackpad (maccurves libinput), scroll scale 0.25 | 00 |
| `05-display-power` | Brightness reaches true off, Aurora Displays & colour daemon, tuned-ppd, 80% battery cap | 01 |
| `06-lock-sleep` | dbus-send so swayidle lock hooks exist | 01 |
| `07-osd-daemon` | Patched daemon, volume/brightness toasts off, auto-restart service | 01 (optional 03 nocapsosd first) |
| `08-capture` | Linshot screenshots and icons on Super+Shift+3/4 | 01 |
| `09-apps` | Brave nightly repo + profile + DRM, Flatpaks, LocalSend ports | 00 |
| `10-audio` | Speaker protection tuning for this Mac | 00 |
| `11-gnome-parity` | GNOME 1:1 Budgie parity (bottom taskbar, Cmd+C/V, Linshot) + Budgie fallback | 02, 08 |

Full module contents and backup exclusions: [BACKUP-MANIFEST.md](BACKUP-MANIFEST.md). How the pieces talk to each other: [ARCHITECTURE.md](ARCHITECTURE.md).

## Restore in one paragraph

Install Aurora Fedora with the GNOME profile. Clone this repo. Unpack the backup zip. Set `BACKUP_DIR` to the unpacked folder. Run `modules/01-core-session/install.sh`, log in to Budgie Desktop once, run modules 02 to 10 in number order, log out and back in, then walk [RESTORE-CHECKLIST.md](RESTORE-CHECKLIST.md). The paste-ready prompt is in [RESTORE-PROMPT.md](RESTORE-PROMPT.md).

## License

Scripts and shims in this repo are MIT (see [LICENSE](LICENSE)). Patches keep their upstream licenses. Credits in [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
