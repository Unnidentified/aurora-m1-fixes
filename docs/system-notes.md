# System Notes (Aurora Fedora Remix 45 / M1 Pro J314s)

These system-level configurations complement the patches and dotfiles in this repository:

## Audio (`speakerguardd-v2`)
- Aurora's speaker protection stack (`speakerguardd-v2`) requires running `aurora-speaker-upgrade` once to fetch the Apple Silicon AID8 tuning firmware and activate the `MacBook Pro Speakers` (`sgv2.voicing.j314`) sink.

## Power Management (`tuned-ppd`)
- Replace the placeholder `power-profiles-daemon` with `tuned` + `tuned-ppd` so Power Saver mode actually caps P-core boost frequencies on Apple Silicon.
- Battery charge limit is set to `80%` for battery longevity.

## Networking & Firewall
- **LocalSend:** Open port `53317/tcp` and `53317/udp` permanently in the `public` `firewalld` zone.

## Screenshots
- **Flameshot (Flatpak):** Bound to `Super+Shift+3` (full screen) and `Super+Shift+4` (region) via Budgie's bridged custom keybindings, saving to `~/Pictures/Screenshots`.

## Displays Panel (`wdisplays`)
- Budgie Control Center has no native display panel on Wayland/labwc (it uses the Mutter DisplayConfig interface, which labwc does not provide; `gnome-control-center` also refuses to run outside GNOME/Unity). Run `scripts/install-display-panel.sh` for a user-local wdisplays install plus a Displays menu entry; wdisplays uses `wlr-output-management`, which labwc supports. A system install (`sudo dnf install wdisplays`) also satisfies the desktop file path Budgie Control Center's introduction page looks for.

## Touchpad Curves (`maccurves`)
- macOS-like pointer acceleration and momentum scrolling are handled separately by [NayamAmarshe/maccurves](https://github.com/NayamAmarshe/maccurves), which patches `libinput`.

## Browser DRM (Brave)
- Widevine CDM (`arm64`) is installed for protected media playback (such as Spotify web).
