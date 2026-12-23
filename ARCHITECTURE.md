# Architecture

Aurora Fedora Remix 45 (`aarch64`), MacBook Pro 14-inch M1 Pro (`J314s`). The machine runs GNOME Shell 51 directly over a clean system layer.

## Component Overview

```mermaid
flowchart TD
    subgraph SYSTEM["System Layer"]
        GRUB["GRUB2 (menu_auto_hide + aurora-harden-grub) and grub-boot-success.timer"]
        HOST["Static Hostname 'aurora' (/etc/hostname via modules/shared)"]
        APP["Brave Origin Nightly (09-apps) + Linshot binary (08-capture)"]
        THEME["Gruvbox-Mono + t3code.svg (02-appearance), XKB gb (03), tuned-ppd + 80% cap (05), audio (10)"]
        TP["maccurves + ProductID 834 libinput + aurora-force-touchd + aurora-trackpad (04-touchpad)"]
        BO["aurora-brightness-off watcher (05-display-power)"]
    end

    GDM["GDM (02-appearance dconf)"] --> GSHELL["GNOME Shell 51 (11-gnome-parity)"]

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

    HOST --> APP
```

## Key System Facts

- **Static hostname vs Brave locks (`modules/shared/` + `09-apps`):** Without `/etc/hostname`, systemd sets transient hostname `aurora` at boot and NetworkManager replaces it with reverse DNS (`2a02-...`) once Wi-Fi connects. Chromium encodes `<hostname>-<pid>` in `SingletonLock` and refuses to auto-clean stale locks across hostname mismatches. Setting static `/etc/hostname` to `aurora` keeps locks resolvable across networks and reboots.
- **GRUB boot counting and hardening (`modules/shared/`):** Fedora `10_reset_boot_success` + `12_menu_auto_hide` resets `boot_success=0` on every GRUB start and expects user `grub-boot-success.timer` (`+2 min` after login) to restore `boot_success=1`. If a prior boot drained to 0%, lost power, or rebooted before 2 minutes, GRUB shows the 5s kernel list automatically. Keep both kernels and never overwrite `/boot/grub2/grub.cfg` without `/usr/lib/aurora/aurora-harden-grub`.
- **Trackpad stack (`modules/04-touchpad/`):** Runs either in Hardware Firmware Mode (`0x21=0`, `0x22`/`0x23` waveform shaping) or Host Force Touch Mode (`0x21=1`, `0x53` over `aurora-force-touchd`). Privileged writes go through `aurora-trackpad-helper` via Polkit.
- **Brightness-0 panel off (`modules/05-display-power/` + `11-gnome-parity`):** Both `aurora-panel-tweaks` (watching `globalScale`) and `aurora-brightness-off.py` (watching sysfs backlight) set `org.gnome.Mutter.DisplayConfig.PowerSaveMode` so brightness `0` shuts the panel off cleanly.
