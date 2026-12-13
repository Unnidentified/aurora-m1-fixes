# 09 Apps

Brave Nightly with working profile and DRM, LocalSend file sharing, Flatpak apps.

## Install

Run `bash modules/09-apps/install.sh` (asks for sudo). It automates:

1. Configure `/etc/yum.repos.d/brave-browser-nightly.repo` (from `modules/09-apps/brave-browser-nightly.repo`) and install `brave-origin-nightly`.
2. Restore the Brave profile from `$BACKUP_DIR/09-apps/BraveSoftware/` (private data: logins and history included, keep the zip private). Caches, crash reports, and lock files are excluded and rebuilt on launch.
3. Restore `mimeapps.list` if non-empty.
4. Add Flathub and install Flatpak apps from `$BACKUP_DIR/09-apps/flatpak-apps.txt`.
5. Open firewalld ports `53317/tcp` and `53317/udp` in zone `public` for LocalSend.
6. Widevine DRM (for Spotify web playback): open Brave settings, Extensions, and make sure Widevine is enabled (downloads on first use).

## Depends on

- Module 00 only.

## Turn off

Remove apps normally. The profile copy is the only irreplaceable part; logins can be redone by hand if skipped.

## Check

- Brave opens with tabs, history, and bookmarks restored.
- Spotify web plays protected audio without errors.
- LocalSend transfers work with another device on the same network.
