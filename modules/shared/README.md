# Shared System-Wide Fixes (GNOME & Budgie)

System-wide fixes shared equally by both desktop sessions (GNOME default and Budgie fallback). Neither environment's module duplicates these.

## 1. Persistent Static Hostname (`aurora`)

- **Issue:** On Aurora without `/etc/hostname`, systemd boots with a transient default hostname (`aurora`), then NetworkManager (`hostname: using hostnamed`) replaces the transient hostname with reverse-DNS / IPv6 names (such as `2a02-...`) once Wi-Fi connects.
- **Impact on Brave Origin Nightly:** Chromium/Brave stores `SingletonLock -> <hostname>-<pid>` in `~/.config/BraveSoftware/Brave-Origin-Nightly/`. If the system restarts after an unclean exit or battery drain while the hostname differs from the lock's hostname, Brave refuses to auto-clear the dead lock and prompts *"The profile appears to be in use by another Brave process (...) on another computer (aurora)"*.
- **Fix:** `sudo hostnamectl hostname aurora` writes `/etc/hostname` so the hostname stays `aurora` across networks and reboots. When hostname matches, Chromium detects dead PIDs automatically and unlocks stale locks safely on launch.

## 2. GRUB Boot Auto-Hide & Kernel Safety

- **How Fedora/Aurora GRUB behaves:** `/etc/grub.d/10_reset_boot_success` and `12_menu_auto_hide` check `boot_success` (or `boot_indeterminate`) and `menu_auto_hide=1` in `/boot/grub2/grubenv`. On every boot GRUB resets `boot_success=0`, hides the menu (`timeout_style=hidden`, `timeout=1`) if the previous boot marked `boot_success=1`, and falls back to showing the 5-second menu (`Aurora Fedora Remix` kernel entries) whenever a prior boot lost power, forced shutdown, or rebooted within 2 minutes before `grub-boot-success.service` ran.
- **Safety rules:**
  - Keep both the current kernel (`7.3.0-58`) and fallback kernel (`7.3.0-57`) BLS entries intact.
  - Never overwrite `/boot/grub2/grub.cfg` with plain `grub2-mkconfig` alone without `/usr/lib/aurora/aurora-harden-grub`, which confines GRUB UUID lookups to the startup NVMe disk.

## Usage

```sh
bash modules/shared/install.sh
```

Read-only verification only:

```sh
bash modules/shared/install.sh --check-only
```
