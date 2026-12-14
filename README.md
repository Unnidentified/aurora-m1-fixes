# aurora-m1-fixes

[![CI](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/ci.yml/badge.svg)](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/ci.yml)
[![Release](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/release.yml/badge.svg)](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/release.yml)

Everything needed to rebuild this setup from zero on **Aurora Fedora Remix 45 (`aarch64`), 14-inch MacBook Pro M1 Pro (`J314s`)**, with **GNOME Shell (default)** and **Budgie Desktop on `labwc` (isolated fallback)** cleanly separated alongside a **Shared System** layer.

The repo holds the steps, scripts, and custom source code. The backup zip holds the machine-specific payloads those steps need. Folder names match 1 to 1: every folder in `modules/` here has the same name in the zip. A fresh agent with only this repo link and the downloaded backup folder can rebuild the machine by following [GUIDE-INSTALL.md](GUIDE-INSTALL.md).

## Screenshots

### GNOME Desktop (Default)

![GNOME 1:1 desktop parity with Budgie](docs/screenshots/gnome-desktop.png)

### Budgie Desktop (Fallback)

![Desktop taskbar with Gruvbox-Mono icons](docs/screenshots/desktop.png)

![Budgie menu with matching Gruvbox-Mono icons](docs/screenshots/menu.png)

Wallpaper (Shared): [docs/screenshots/wallpaper.jpg](docs/screenshots/wallpaper.jpg)

## Modules (Separated by Scope)

### Shared System-Wide (`GNOME` & `Budgie`)

| Module | What it does | Needs |
| --- | --- | --- |
| `00-base-install` | Exact Aurora installer path (Fedora 45 GNOME base) | Nothing |
| `shared` | Persistent static hostname (`aurora`, prevents Brave lock breaks on reverse-DNS) & GRUB `menu_auto_hide` verification | `00` |
| `02-appearance` | Dark theme (`Pocillo-dark`), `Gruvbox-Mono` + `t3code.svg`, cursors, wallpaper, GDM look | `00` |
| `04-touchpad` | macOS-feel trackpad (`maccurves` libinput), scroll scale `0.25` | `00` |
| `05-display-power` | `aurora-brightness-off.py` (Mutter on GNOME, DPMS on Budgie), `tuned-ppd`, 80% battery cap; Budgie-only `displaycolor/` is gated to Budgie | `00` |
| `08-capture` | Shared `linshot` binary/icons/desktop entry (`aurora-screenshot-binds` watcher is gated to Budgie/labwc) | `00` |
| `09-apps` | Brave Origin Nightly repo + profile + DRM (relies on `shared` hostname), Flatpaks, LocalSend ports | `00`, `shared` |
| `10-audio` | Speaker protection tuning (`aurora-speaker-upgrade`) for this Mac | `00` |

### GNOME Desktop (Default)

| Module | What it does | Needs |
| --- | --- | --- |
| `11-gnome-parity` | GNOME Shell 51 extensions (`dash-to-panel`, `appindicator`, `caffeine`, `aurora-app-menu`, `aurora-workspaces`, `aurora-panel-tweaks`, `aurora-cmd-clipboard`), Linshot binds, hides Budgie-only desktop entries | `shared`, `02`, `08`, `09` |

### Budgie Desktop (Fallback)

| Module | What it does | Needs |
| --- | --- | --- |
| `01-core-session` | Budgie on custom `labwc` (`PR #3227` swipes), icon-tasklist patches `0001-0003`, `aurora-notch-margin`, `display-config-shim`, labwc config | `00` |
| `03-keyboard` | Shared British Apple XKB layout (`gb`) + Budgie/labwc key repeat watcher, `nocapsosd`, `aurora-cmd-clipboard` | `01` |
| `06-lock-sleep` | `dbus-send` so `budgie-daemon` spawns `swayidle` before-sleep lock hooks | `01` |
| `07-osd-daemon` | Patched `budgie-daemon` (`show-osd` toggle), gated to Budgie via `ExecCondition` | `01` (optional `03` `nocapsosd` first) |

Full module contents and backup exclusions: [BACKUP-MANIFEST.md](BACKUP-MANIFEST.md). How the pieces talk to each other: [ARCHITECTURE.md](ARCHITECTURE.md).

## Restore in one paragraph

Install Aurora Fedora with the GNOME profile (`00-base-install`). Clone this repo and unpack the backup zip (`BACKUP_DIR`). Run `modules/shared/install.sh` and the shared modules (`02`, `04`, `05`, `08`, `09`, `10`). Install `modules/11-gnome-parity/install.sh` for the default GNOME desktop, and optionally run `modules/01-core-session`, `03`, `06`, `07` if you want the Budgie Desktop fallback at GDM. Walk [RESTORE-CHECKLIST.md](RESTORE-CHECKLIST.md). The paste-ready prompt is in [RESTORE-PROMPT.md](RESTORE-PROMPT.md).

## License

Scripts and shims in this repo are MIT (see [LICENSE](LICENSE)). Patches keep their upstream licenses. Credits in [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
