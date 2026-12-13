# 09 Apps

Brave with working profile and DRM, LocalSend file sharing, Flatpak apps.

## Install

1. Brave (needs sudo for the repo package):

   ```sh
   sudo dnf install -y brave-origin-nightly
   ```

   Exact package on the original machine: `brave-origin-nightly` from the Brave rpm repo (the dnf install also pulls `brave-keyring`).

2. Restore the Brave profile from the zip (private data: logins and history included, keep the zip private):

   ```sh
   mkdir -p ~/.config/BraveSoftware
   rsync -a "$BACKUP_DIR/09-apps/BraveSoftware/" ~/.config/BraveSoftware/
   ```

   Cache folders were left out of the zip on purpose. Brave rebuilds them.

3. Widevine DRM (for Spotify web playback): open Brave settings, Extensions, make sure Widevine is enabled. The component downloads once on first use. Nothing to copy.

4. Flatpak apps (list in the zip file `09-apps/flatpak-apps.txt`):

   ```sh
   flatpak remote-add --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
   while read -r app; do flatpak install -y flathub "$app"; done < "$BACKUP_DIR/09-apps/flatpak-apps.txt"
   ```

5. LocalSend firewall ports (needs sudo):

   ```sh
   sudo firewall-cmd --permanent --zone=public --add-port=53317/tcp --add-port=53317/udp
   sudo firewall-cmd --reload
   ```

## Depends on

- Module 00 only.

## Turn off

Remove apps normally. The profile copy is the only irreplaceable part; logins can be redone by hand if skipped.

## Check

- Brave opens with tabs, history, and bookmarks restored.
- Spotify web plays protected audio without errors.
- LocalSend transfers work with another device on the same network.
