# Architecture

Budgie 10.10.4 on `labwc`, Aurora Fedora Remix 45, `aarch64`, MacBook Pro 14 inch M1 Pro (`J314s`). Repo is split into numbered modules in `modules/`. Each module README is the source of truth for that piece.

## Component Overview

```mermaid
flowchart TD
    GDM["GDM (module 02 dconf)"] -->|Starts session| BS["budgie-session"]
    BS --> LW["/usr/local/bin/labwc (PR #3227 patched)"]
    BS --> BP["budgie-panel (patched icon-tasklist 0001-0003)"]
    BS --> LWB["labwc-bridge + display-config-shim"]
    SVC["aurora-budgie-daemon.service (module 07)"] --> BD["patched budgie-daemon"]
    BD --> SI["swayidle: idle dim/lock, before-sleep gtklock"]
    BD -.->|optional nocapsosd preload| BD
    LWB -->|Rewrites rc.xml on input changes| RC["~/.config/budgie-desktop/labwc/rc.xml"]
    ANM["aurora-notch-margin --watch"] -->|Maintains notch margin| RC
    ASB["aurora-swipe-binds --watch"] -->|Reinserts swipe binds| RC
    RW["aurora-repeat-watcher"] -->|Reinserts repeatRate/Delay| RC
    SB["aurora-screenshot-binds"] -->|Strips shadowing grim binds| RC
    GS["gsettings fragments per module"] -->|Themes, touchpad, layout, shortcuts| LWB
    LWB -->|3476x2256 @120Hz 2x + custom binds| LW
    CC["aurora-cmd-clipboard + aurora-focused-app"] -->|Super+V paste, focus-aware| LW
    BO["aurora-brightness-off watcher"] -->|DPMS off at brightness 0| LW
    ACD["aurora-color-daemon (module 05)"] -->|CTM matrix via socket| CTM["aurora-ctm-helper (DRM CRTC)"]
    AD["aurora-displays (module 05)"] -->|Outputs & Night Light| BS
```

## Key facts for agents

- The bridge regenerates `rc.xml` and drops elements it does not manage. Anything the bridge template lacks (notch margin, swipe binds, key repeat) needs a watcher that maintains it, or a dconf custom keybinding the bridge templates (use full paths in the `custom-keybindings` list, short names crash its sync).
- `budgie-daemon` must run as the module 07 systemd user service with `Hidden=true` in `~/.local/share/applications/org.buddiesofbudgie.BudgieDaemon.desktop`. A manual launch inherits the launcher cgroup and dies when that cgroup is cleaned up, taking `swayidle` and wallpaper redraw with it.
- OSD suppression lives in the daemon (`show-osd` setting). The `nocapsosd` preload only covers the Caps Lock toast path in stock code and is applied conditionally by the module 07 launcher when `~/.local/lib/nocapsosd.so` exists.
- Lock hooks exist only while `dbus-send` is present (module 06). Without it the daemon spawns no `swayidle` and lid close suspends unlocked.
- Display mode has two writers that must agree: the shim toml (bridge applies at login, `aurora-displays` writes it on Apply) and the labwc autostart `wlr-randr` line.
- `aurora-displays`, `aurora-notch-margin`, `aurora-color-daemon`, and `aurora-ctm-helper` are custom repo components installed into `/usr/local/bin/`, not upstream Aurora RPM packages.
