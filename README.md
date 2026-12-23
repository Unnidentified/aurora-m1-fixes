# aurora-m1-fixes

[![CI](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/ci.yml/badge.svg)](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/ci.yml)
[![Release](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/release.yml/badge.svg)](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/release.yml)

Everything needed to rebuild this GNOME setup from zero on **Aurora Fedora Remix 45 (`aarch64`), 14-inch MacBook Pro M1 Pro (`J314s`)**.

The repo holds the steps, scripts, patches, and custom source code. The backup folder holds the machine-specific payloads those steps need. Folder names match 1 to 1: every folder in `modules/` here has the same name in the backup. A fresh agent with only this repo link and the backup folder can rebuild the machine by following [GUIDE-INSTALL.md](GUIDE-INSTALL.md).

## Screenshot

![GNOME desktop with dark bottom taskbar](docs/screenshots/gnome-desktop.png)

Wallpaper: [docs/screenshots/wallpaper.jpg](docs/screenshots/wallpaper.jpg)

## Modules

### System Layer

| Module | What it does | Needs |
| --- | --- | --- |
| `00-base-install` | Exact Aurora installer path (Fedora 45 GNOME base) | Nothing |
| `shared` | Persistent static hostname (`aurora`, prevents Brave lock breaks on reverse-DNS) and GRUB `menu_auto_hide` verification | `00` |
| `02-appearance` | Dark theme (`Pocillo-dark`), `Gruvbox-Mono` + `t3code.svg`, cursors, wallpaper, GDM look | `00` |
| `03-keyboard` | British Apple XKB layout (`~/.config/xkb/symbols/gb`) and macOS repeat timing | `00` |
| `04-touchpad` | macOS-feel trackpad (`maccurves` + ProductID 834 libinput patch), `aurora-force-touchd`, and live `aurora-trackpad` configurator | `00` |
| `05-display-power` | `aurora-brightness-off.py` (Mutter `PowerSaveMode`), `tuned-ppd`, 80% battery cap | `00` |
| `08-capture` | `linshot` binary/icons/desktop entry and GNOME `Super+Shift+3/4` keybindings | `00` |
| `09-apps` | Brave Origin Nightly repo + profile + DRM (relies on `shared` hostname), Flatpaks, LocalSend ports | `00`, `shared` |
| `10-audio` | Speaker protection tuning (`aurora-speaker-upgrade`) for this Mac | `00` |

### GNOME Desktop

| Module | What it does | Needs |
| --- | --- | --- |
| `11-gnome-parity` | GNOME Shell 51 extensions (`dash-to-panel`, `appindicator`, `caffeine`, `aurora-app-menu`, `aurora-workspaces`, `aurora-panel-tweaks`, `aurora-cmd-clipboard`) and Linshot binds | `shared`, `02`, `08`, `09` |

Full module contents and backup exclusions: [BACKUP-MANIFEST.md](BACKUP-MANIFEST.md). How the pieces talk to each other: [ARCHITECTURE.md](ARCHITECTURE.md).

## Restore in one paragraph

Install Aurora Fedora with the GNOME profile (`00-base-install`). Clone this repo and set `BACKUP_DIR` to the backup folder. Run `modules/shared/install.sh`, the system modules (`02`, `03`, `04`, `05`, `08`, `09`, `10`), and `modules/11-gnome-parity/install.sh`. Walk [RESTORE-CHECKLIST.md](RESTORE-CHECKLIST.md). The paste-ready prompt is in [RESTORE-PROMPT.md](RESTORE-PROMPT.md).

## License

Scripts and shims in this repo are MIT (see [LICENSE](LICENSE)). Patches keep their upstream licenses. Credits in [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
