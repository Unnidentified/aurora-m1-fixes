# aurora-m1-fixes

[![CI](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/ci.yml/badge.svg)](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/ci.yml)
[![Release](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/release.yml/badge.svg)](https://github.com/Unnidentified/aurora-m1-fixes/actions/workflows/release.yml)

Patches, Wayland compositor configs, and desktop fixes for **Aurora Fedora Remix 45** (Budgie 10.10.4 on `labwc`) on a **14" MacBook Pro M1 Pro (`J314s`)**.

## What This Fixes

| Area | Component | Problem Solved |
| --- | --- | --- |
| Taskbar HiDPI blur | `patches/budgie-desktop/0001-*.patch` | Draws `icon-tasklist` icons directly onto the target surface instead of upscaling a 1x buffer |
| Taskbar icon pack flip | `patches/budgie-desktop/0002-*.patch` | Reloads tasklist icons immediately on `gtk-icon-theme-name` changes |
| Trackpad workspace swipes | `patches/labwc/` | Adds 3-finger swipe `<mousebind>` support to `labwc` 0.20.3 (PR #3227) and keeps binds across Budgie bridge rewrites |
| Caps Lock OSD toast | `budgie/nocapsosd/` | Suppresses the `budgie-daemon` Caps Lock OSD popup via a targeted `LD_PRELOAD` shim |
| Display resolution & scale | `budgie/config/display-config-shim.toml` | Sets `3476x2256 @ 120Hz` at `2.0x` scale for Budgie's display shim |
| GDM styling | `gdm/00-aurora` | Applies `Pocillo-dark`, `Gruvbox-Mono`, `macOS` cursor, and Aurora wallpaper to GDM |
| Shortcuts & touchpad | `scripts/apply-gsettings.sh` | Sets adaptive touchpad acceleration, `1.046` text scaling (~9% smaller than native), and macOS-style `Super` shortcuts |

## Quick Start

1. **Apply gsettings (themes, text scaling, touchpad, shortcuts):**
   ```sh
   ./scripts/apply-gsettings.sh
   ```
2. **Suppress the Caps Lock OSD in `budgie-daemon`:**
   ```sh
   ./budgie/nocapsosd/install.sh
   ```
3. **Copy the display config shim (optional, for 14" MBP `3476x2256 @ 2.0x`):**
   ```sh
   install -Dm644 budgie/config/display-config-shim.toml ~/.config/budgie-desktop/display-config-shim.toml
   ```

See [docs/setup-guide.md](docs/setup-guide.md) for building and applying the `budgie-desktop` and `labwc` source patches, GDM configuration, and rollback steps.

## Documentation

- [Architecture](docs/architecture.md) — How Budgie, `labwc`, `labwc-bridge`, and the shims interact
- [Setup Guide](docs/setup-guide.md) — Step-by-step build, install, and rollback instructions
- [System Notes](docs/system-notes.md) — Audio (`speakerguardd-v2`), power (`tuned-ppd`), 80% battery limit, firewalld, and browser DRM notes
- [macOS parity Phase 1](docs/macos-parity-phase1/HIGHLIGHTS.md) — Display, power, input, and hardware extraction from macOS for Linux parity (#9)
- [macOS parity audit (expanded)](docs/macos-parity-phase1/AUDIT.md) — Decoded timings, brightness curves, pmset statistics, battery/SMC/HID inventories, and load probe for #9

## License & Attributions

Repository scripts and shims are licensed under the [MIT License](LICENSE). Upstream patches retain their original project licenses; see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
