# 09 Apps [Shared — GNOME & Budgie]

Brave Nightly with working profile and DRM, LocalSend file sharing, Flatpak apps.

## Install

Run `bash modules/09-apps/install.sh` (asks for sudo). It automates:

1. Ensure the shared static hostname (`aurora`, via `modules/shared/install.sh`) is set so NetworkManager reverse-DNS changes cannot break Chromium's `SingletonLock` across reboots or networks.
2. Configure `/etc/yum.repos.d/brave-browser-nightly.repo` (from `modules/09-apps/brave-browser-nightly.repo`) and install `brave-origin-nightly`.
3. Restore the Brave profile from `$BACKUP_DIR/09-apps/BraveSoftware/` (excluding `Singleton*`, `Crash Reports`, and `GPUPersistentCache`; private data: keep the zip private).
4. Restore `mimeapps.list` if non-empty.
5. Add Flathub and install Flatpak apps from `$BACKUP_DIR/09-apps/flatpak-apps.txt`.
6. Open firewalld ports `53317/tcp` and `53317/udp` in zone `public` for LocalSend.
7. Widevine DRM (for Spotify web playback): open Brave settings, Extensions, and make sure Widevine is enabled (downloads on first use).

## Depends on

- `00-base-install` and `modules/shared` (hostname `aurora`).

## Turn off

Remove apps normally. The profile copy is the only irreplaceable part; logins can be redone by hand if skipped.

## Check

- Brave opens with tabs, history, and bookmarks restored.
- Spotify web plays protected audio without errors.
- LocalSend transfers work with another device on the same network.
