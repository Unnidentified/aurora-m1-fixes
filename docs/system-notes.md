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
- Decision (#7, 2026-12-13): keep maccurves, do not replace with omarchy-trackpad-plus. That tool requires Omarchy's Quickshell shell and Lua Hyprland config (`hyprctl`, Hyprland 0.56.2); its custom curves reach libinput through Hyprland device settings. labwc/wlroots exposes only adaptive/flat profiles and speed, so custom curves on Budgie/labwc are only possible inside patched libinput, which is what maccurves does (compositor-agnostic, works on labwc today). Its built-in palm rejection covers external Magic Trackpad 0265 only, not the built-in SPI trackpad. Portability of current settings if it ever were viable on Hyprland: scroll scale 0.082 to Scroll Speed about 0.08, touchpad speed 0.1/adaptive to its System profile plus Pointer Speed, `LIBINPUT_TOUCHPAD_PALM=stock` to System default palm. No equivalent needed today.
- Scroll scale: `/etc/libinput/macos-scroll-scale` holds `0.082` (about 1/12, tuned for Chromium vertical scrolling per maccurves docs: Chromium turns each libinput scroll pixel into about 12 page pixels, Firefox about 4, macOS apps 1). At 0.082, GTK system apps scroll at roughly 1/12 speed (#3) and the horizontal axis is too small for Brave back/forward overscroll to trigger in one swipe (#4). Measured with wev on 2026-12-13 at 0.082: slow vertical scroll summed about 117 axis units in 2.1s, fast flick about 240, slow horizontal swipe only about 15 units total, fast about 19. `LIBINPUT_TOUCHPAD_SCROLL_SCALE=0.25` in `~/.config/environment.d/99-maccurves.conf` overrides the file from next login (env takes precedence in the maccurves patch): GTK apps about 3x faster, Brave vertical faster, horizontal swipes reach the nav threshold sooner. Tradeoff pending on-hardware feel test after reboot; revert by deleting the env variable.

## Browser DRM (Brave)
- Widevine CDM (`arm64`) is installed for protected media playback (such as Spotify web).
