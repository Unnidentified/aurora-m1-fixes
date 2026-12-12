# aurora-m1-fixes

Patches, configs, and scripts for running Aurora Fedora Remix 45 (Budgie 10.10.4 on labwc) on a 14" MacBook Pro M1 Pro (J314s).

## Contents

- `patches/budgie-desktop/` — Two patches against Budgie 10.10.4 (submitted upstream in [BuddiesOfBudgie/budgie-desktop#1059](https://github.com/BuddiesOfBudgie/budgie-desktop/pull/1059)):
  1. `0001-icon-tasklist-draw-icons-directly-to-avoid-HiDPI-ups.patch` — Draws tasklist icons directly onto the target surface to avoid HiDPI upscale blur.
  2. `0002-icon-tasklist-reload-icons-when-the-icon-theme-chang.patch` — Reloads tasklist icons on `gtk-icon-theme-name` changes so the taskbar stays in sync with the active icon pack.
- `patches/labwc/` — Touchpad gesture support:
  - `pr3227-rebased-onto-0.20.3.patch` — labwc PR #3227 rebased onto 0.20.3 for 3-finger swipe workspace gestures.
  - `aurora-swipe-binds` — Watcher that reinserts the 3-finger swipe `<mousebind>` entries into `~/.config/budgie-desktop/labwc/rc.xml` if Budgie's bridge rewrites it.
  - `rollback.sh` — Restores stock `/usr/bin/labwc` and removes swipe binds.
- `budgie/nocapsosd/` — Tiny `LD_PRELOAD` shim (`nocapsosd.c`) and `BudgieDaemon` desktop override to suppress the Caps Lock OSD toast.
- `budgie/config/` — `display-config-shim.toml` for `3476x2256 @ 120Hz` at `2.0x` scale.
- `gdm/` — `00-aurora` dconf profile for GDM styling.
- `scripts/apply-gsettings.sh` — Applies GTK/icon theme, `1.046` text scaling, adaptive touchpad profile, and macOS-style `Super` shortcuts.

## Related System Setup Notes

- **Audio:** `aurora-speaker-upgrade` + `speakerguardd-v2`
- **Power:** `tuned-ppd` (replaces placeholder `power-profiles-daemon`) and 80% battery charge limit
- **LocalSend:** `firewalld` `public` zone port `53317/tcp` + `53317/udp`
- **Touchpad curves:** [maccurves](https://github.com/NayamAmarshe/maccurves) (separate repository)
