# Architecture

Aurora Fedora Remix 45 (`aarch64`), MacBook Pro 14-inch M1 Pro (`J314s`). The architecture separates **Shared System** components from the **GNOME Desktop (Default)** and **Budgie Desktop (Fallback)** layers so neither desktop's watchers or hacks leak into the other.

## Component Overview

```mermaid
flowchart TD
    subgraph SHARED["Shared System Layer (GNOME & Budgie)"]
        GRUB["GRUB2 (menu_auto_hide + aurora-harden-grub) & grub-boot-success.timer"]
        HOST["Static Hostname 'aurora' (/etc/hostname via modules/shared)"]
        APP["Brave Origin Nightly (09-apps) + Linshot binary (08-capture)"]
        THEME["Gruvbox-Mono + t3code.svg (02-appearance), maccurves (04), tuned-ppd + 80% cap (05), audio (10)"]
        BO["aurora-brightness-off watcher (05-display-power)"]
    end

    GDM["GDM (02-appearance dconf)"] -->|Default Session| GSHELL["GNOME Shell 51 (11-gnome-parity)"]
    GDM -->|Fallback Session| BS["budgie-session (01-core-session)"]

    subgraph GNOME["GNOME Desktop Layer (11-gnome-parity)"]
        DTP["dash-to-panel (36px dark bottom bar)"]
        AM["aurora-app-menu (compact popup + Super+A)"]
        AW["aurora-workspaces (4 sharp rectangles, 0ms update)"]
        APT["aurora-panel-tweaks (0ms workspace switch, no Linshot anim, brightness-0 Mutter DPMS, no leaf icon)"]
        ACC["aurora-cmd-clipboard (Super+C/V via VirtualInputDevice)"]
        GSHELL --> DTP
        GSHELL --> AM
        GSHELL --> AW
        GSHELL --> APT
        GSHELL --> ACC
        BO -->|Mutter PowerSaveMode| GSHELL
    end

    subgraph BUDGIE["Budgie Desktop Fallback (01, 03, 06, 07, 08, 05-displaycolor)"]
        BS --> LW["/usr/local/bin/labwc (PR #3227 patched)"]
        BS --> BP["budgie-panel (patched icon-tasklist 0001-0003)"]
        BS --> LWB["labwc-bridge + display-config-shim"]
        SVC["aurora-budgie-daemon.service (07, ExecCondition=Budgie)"] --> BD["patched budgie-daemon + swayidle"]
        LWB --> RC["~/.config/budgie-desktop/labwc/rc.xml"]
        WATCH["aurora-notch-margin + swipe-binds + repeat-watcher + screenshot-binds (ExecCondition=Budgie)"] --> RC
        BCMD["aurora-cmd-clipboard + aurora-focused-app (03)"] --> LW
        ACD["aurora-color-daemon (05, ExecCondition=Budgie) -> aurora-ctm-helper"] --> LW
        BO -->|aurora-dpms| LW
    end

    HOST --> APP
```

## Key Separation & System Facts

- **Static hostname vs Brave locks (`modules/shared/` + `09-apps`):** Without `/etc/hostname`, systemd sets transient hostname `aurora` at boot and NetworkManager replaces it with reverse DNS (`2a02-...`) once Wi-Fi connects. Chromium encodes `<hostname>-<pid>` in `SingletonLock` and refuses to auto-clean stale locks across hostname mismatches. Setting static `/etc/hostname` to `aurora` keeps locks resolvable across networks and reboots.
- **GRUB boot counting & hardening (`modules/shared/`):** Fedora `10_reset_boot_success` + `12_menu_auto_hide` resets `boot_success=0` on every GRUB start and expects user `grub-boot-success.timer` (`+2 min` after login) to restore `boot_success=1`. If a prior boot drained to 0%, lost power, or rebooted before 2 minutes, GRUB shows the 5s kernel list (`7.3.0-58` and `7.3.0-57`) automatically. Keep both kernels and never overwrite `/boot/grub2/grub.cfg` without `/usr/lib/aurora/aurora-harden-grub`.
- **Session isolation:** Budgie-only user services (`aurora-budgie-daemon`, `aurora-repeat-watcher`, `aurora-screenshot-binds`, `aurora-color`) carry `ExecCondition` gating for `Budgie` so they remain idle under GNOME. Budgie display apps (`org.aurora.Displays`, `org.aurora.NightLight`, `org.buddiesofbudgie.DisplayConfig`) carry `OnlyShowIn=Budgie;`.
- **Shared watcher (`aurora-brightness-off.py`):** Detects GNOME (`org.gnome.Mutter.DisplayConfig`) vs `labwc` dynamically at runtime.
- **Budgie bridge facts (fallback):** `labwc-bridge` regenerates `rc.xml` and drops unmanaged elements, so Budgie uses watchers (`aurora-notch-margin`, `aurora-swipe-binds`, `aurora-repeat-watcher`, `aurora-screenshot-binds`) plus `aurora-budgie-daemon.service` with `Hidden=true` on `BudgieDaemon.desktop`.
