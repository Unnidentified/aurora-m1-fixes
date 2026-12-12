# Architecture

This repository targets **Budgie 10.10.4 on `labwc`** running on **Aurora Fedora Remix 45** (`aarch64`, Apple M1 Pro `J314s`).

## Component Overview

```mermaid
flowchart TD
    GDM["GDM (00-aurora dconf)"] -->|Starts session| BS["budgie-session"]
    BS --> LW["/usr/local/bin/labwc (PR #3227 patched)"]
    BS --> BD["budgie-daemon (LD_PRELOAD nocapsosd.so)"]
    BS --> BP["budgie-panel (patched icon-tasklist)"]
    BS --> LWB["labwc-bridge + display-config-shim"]

    LWB -->|Rewrites rc.xml on input changes| RC["~/.config/budgie-desktop/labwc/rc.xml"]
    ASB["aurora-swipe-binds (--watch)"] -->|Reinserts 3-finger swipe binds| RC
    GS["gsettings (apply-gsettings.sh)"] -->|Themes, touchpad, Super shortcuts| LWB
    LWB -->|Applies 3476x2256 @ 120Hz 2x| LW
```

## How Each Fix Works

### 1. Budgie `icon-tasklist` Patches
- **Direct HiDPI drawing (`0001-icon-tasklist-draw-icons-directly-to-avoid-HiDPI-ups.patch`):** Stock `Icon.vala` renders into an intermediate scale-1 surface and upscales it, causing blurry taskbar icons at `scale = 2.0`. The patch draws directly onto the target surface at native device scale.
- **Icon-theme reload (`0002-icon-tasklist-reload-icons-when-the-icon-theme-chang.patch`):** Connects `GtkSettings::notify::gtk-icon-theme-name` so the tasklist refreshes its cached pixbufs whenever the desktop icon theme changes, rather than staying stale until an applet setting is toggled.

### 2. `labwc` 3-Finger Swipe Gestures
- **`pr3227-rebased-onto-0.20.3.patch`:** Adds `action="swipe"` `<mousebind>` support to `labwc` 0.20.3. Installed to `/usr/local/bin/labwc` so it shadows `/usr/bin/labwc` without modifying RPM-managed binaries.
- **`aurora-swipe-binds`:** Budgie's `labwc-bridge` regenerates `~/.config/budgie-desktop/labwc/rc.xml` whenever input settings change and strips unknown `<mousebind>` elements. `aurora-swipe-binds --watch` polls `rc.xml` mtime and reinserts the 3-finger `GoToDesktop` swipe bindings inside `<context name="Desktop">`.

### 3. Caps Lock OSD Suppression (`nocapsosd`)
- `budgie/nocapsosd/nocapsosd.c` overrides `gdk_keymap_get_caps_lock_state(void *keymap)` to always return `0`.
- `org.buddiesofbudgie.BudgieDaemon.desktop` applies `LD_PRELOAD` **only** to `budgie-daemon`, leaving `budgie-panel` and other session processes untouched.

### 4. Display & Notch Alignment
- `budgie/config/display-config-shim.toml` locks the internal panel (`fd0b0a06`) to `3476x2256` at `120.001 Hz` (`scale = 2.0`).
- Combined with `text-scaling-factor = 1.046`, GTK text renders ~9% smaller than native `3024x1964 @ 2.0x` while preserving crisp 2x integer compositor scaling.
