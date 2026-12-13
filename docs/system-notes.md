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

## Touchpad Curves (`maccurves`)
- macOS-like pointer acceleration and momentum scrolling are handled separately by [NayamAmarshe/maccurves](https://github.com/NayamAmarshe/maccurves), which patches `libinput`.

## Browser DRM (Brave)
- Widevine CDM (`arm64`) is installed for protected media playback (such as Spotify web).

## Displays Settings (Aurora Displays, #13)
- Budgie Control Center has no display panel on Wayland/labwc (its panels use the Mutter DisplayConfig interface, which labwc does not provide; `gnome-control-center` also refuses to run outside GNOME/Unity). Aurora ships `org.aurora.Displays` (`/usr/local/bin/aurora-displays`, already in Budgie menu favorites) which fills the role: eDP-1 enabled, resolution, refresh, scale, rotation, primary display, plus Night Light and True Tone tabs, applied through Budgie's display service. Verified launching and reading the current mode (3476x2256, 120 Hz, 2x) on 2026-12-13. Other GNOME-only panels missing in Budgie: color (covered by colord + `aurora-color`), privacy (partly in the lock panel), search (Budgie menu), wellbeing (partly usage panel), online-accounts, wacom (no hardware); bluetooth/about/system/users exist under Budgie names (wifi, info-overview, user-accounts).
