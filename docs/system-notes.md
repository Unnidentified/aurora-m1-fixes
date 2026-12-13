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

## Cmd+V Paste (`cmdclipboard`)
- Super+V pastes like macOS Cmd+V in GUI apps and in terminals. `budgie/cmdclipboard/install.sh` builds `aurora-focused-app` (reads the activated toplevel from wlr-foreign-toplevel-management), installs the `aurora-cmd-clipboard.py` helper, and adds a `<Super>v` custom keybinding through the bridge (full paths in the custom-keybindings list; short names crash the bridge sync). GUI windows get synthetic Ctrl+V via wtype. Terminals get clipboard text typed inside bracketed-paste markers, because synthetic Ctrl+Shift+V does not trigger terminal paste under wlroots (wtype sends keycode 9 for every key on its own mini-keymap, which accel matching on the compositor keymap reads as Escape). Super+C stays clear-notifications, so copy/cut helpers exist in the script but are not bound.

## Keyboard Parity (macOS)
- Layout: British (`xkb gb`, matching macOS `com.apple.keylayout.British` and the ISO keyboard), with custom symbols in `budgie/keyboard/gb` installed to `~/.config/xkb/symbols/gb`: stock xkb gb is the IBM UK layout (Shift+2 is a quote, section key is grave), Apple GB keycaps are Shift+2 @, Option+2 euro, the key left of 1 is section/plusminus. Karabiner on macOS was stock (no remapping), and Linux hid-apple defaults (no ctrl/cmd/opt swaps, `fnmode` auto) already match; Super is Cmd for the bridged shortcuts in `scripts/apply-gsettings.sh`.
- Key repeat: 500ms initial delay, then 83ms (12/s), matching macOS repeat timing. The labwc bridge does not sync GNOME repeat settings and drops `repeatRate`/`repeatDelay` from rc.xml on rewrite, so `budgie/keyboardrepeat/` runs a watcher that re-inserts them after each bridge write.
- Deliberate deviations: workspace switching stays on Super+Ctrl+arrow / Super+PageUp-Down (macOS uses plain Ctrl+arrow, which would break Ctrl+arrow word navigation in Linux editors; macOS word navigation is Cmd/Alt+arrow).

## Brightness Zero Means Off (`brightnessoff`)
- The `apple-panel-bl` driver maps brightness 0 to DAC 0, which the DCP firmware clamps to a minimum glow (Asahi `dcp_backlight.c` `calculate_dac`, `iDAC out of range` in the kernel log). `budgie/brightnessoff/install.sh` installs `aurora-dpms` (a small `wlr-output-power-management` client) plus a user service that powers the output off at brightness 0 and back on above 0, with no modeset in between. Pressing brightness-up from 0 wakes the panel at the first step.

## Touchpad Curves (`maccurves`)
- macOS-like pointer acceleration and momentum scrolling are handled separately by [NayamAmarshe/maccurves](https://github.com/NayamAmarshe/maccurves), which patches `libinput`.
- Decision (#7, 2026-12-13): keep maccurves, do not replace with omarchy-trackpad-plus. That tool requires Omarchy's Quickshell shell and Lua Hyprland config (`hyprctl`, Hyprland 0.56.2); its custom curves reach libinput through Hyprland device settings. labwc/wlroots exposes only adaptive/flat profiles and speed, so custom curves on Budgie/labwc are only possible inside patched libinput, which is what maccurves does (compositor-agnostic, works on labwc today). Its built-in palm rejection covers external Magic Trackpad 0265 only, not the built-in SPI trackpad. Portability of current settings if it ever were viable on Hyprland: scroll scale 0.082 to Scroll Speed about 0.08, touchpad speed 0.1/adaptive to its System profile plus Pointer Speed, `LIBINPUT_TOUCHPAD_PALM=stock` to System default palm. No equivalent needed today.
- Scroll scale: `/etc/libinput/macos-scroll-scale` holds `0.082` (about 1/12, tuned for Chromium vertical scrolling per maccurves docs: Chromium turns each libinput scroll pixel into about 12 page pixels, Firefox about 4, macOS apps 1). At 0.082, GTK system apps scroll at roughly 1/12 speed (#3) and the horizontal axis is too small for Brave back/forward overscroll to trigger in one swipe (#4). Measured with wev on 2026-12-13 at 0.082: slow vertical scroll summed about 117 axis units in 2.1s, fast flick about 240, slow horizontal swipe only about 15 units total, fast about 19. `LIBINPUT_TOUCHPAD_SCROLL_SCALE=0.25` in `~/.config/environment.d/99-maccurves.conf` overrides the file from next login (env takes precedence in the maccurves patch): GTK apps about 3x faster, Brave vertical faster, horizontal swipes reach the nav threshold sooner. Tradeoff pending on-hardware feel test after reboot; revert by deleting the env variable.

## Screen Locking (`dbus-send` requirement)
- Budgie's screenlock silently disables swayidle (idle dim/lock, before-sleep gtklock) when `dbus-send` is absent; lid close then suspends without locking (journal: `dbus-send is not found for screenlocking`). Run `scripts/install-dbus-send.sh` for a user-local install, or `sudo dnf install dbus-tools` system-wide. Restart `budgie-daemon` afterwards.

## Browser DRM (Brave)
- Widevine CDM (`arm64`) is installed for protected media playback (such as Spotify web).

## OSD Toasts Off (`show-osd`)
- Volume and brightness overlays are disabled via the patched budgie-daemon (patch 0004, upstream BuddiesOfBudgie/budgie-desktop#1061): `gsettings set org.buddiesofbudgie.budgie-daemon show-osd false`. The daemon reads the setting on every OSD request, so toggling it needs no restart. Install or rebuild with `scripts/install-osd-daemon.sh` (user-local binary + schema + desktop override, preserving the nocapsosd preload). Volume and brightness adjustments themselves are unaffected; only the popup window is suppressed.
- The patched daemon runs as the `aurora-budgie-daemon.service` user service (`Restart=always`, session autostart set `Hidden=true` to avoid a duplicate). Do not launch it manually with setsid/nohup: a manual launch inherits the launching shell's cgroup and dies when that cgroup is cleaned up, which takes swayidle (idle/lid lock hooks) and wallpaper redraw on resume with it. The service restarts it within seconds if it ever exits.

## Icon Artwork Sizes (Gruvbox-Mono, taskbar vs menu)
- Gruvbox-Mono ships two artwork sets per app: 16/22/24 dirs use beige outline art, 32/48/scalable use dark plates. The Budgie menu looks up 24px (outline set) while the taskbar looks up 32px (plate set), so the same apps looked different in the two places (Terminal beige in menu, charcoal in taskbar). `scripts/sync-gruvbox-icon-sizes.sh` copies the 24px artwork over the larger dirs for the pinned launchers and rebuilds the icon cache; restart the panel afterwards. Re-run after theme updates.

## Displays Settings (Aurora Displays, #13)
- Budgie Control Center has no display panel on Wayland/labwc (its panels use the Mutter DisplayConfig interface, which labwc does not provide; `gnome-control-center` also refuses to run outside GNOME/Unity). Aurora ships `org.aurora.Displays` (`/usr/local/bin/aurora-displays`, already in Budgie menu favorites) which fills the role: eDP-1 enabled, resolution, refresh, scale, rotation, primary display, plus Night Light and True Tone tabs, applied through Budgie's display service. Verified launching and reading the current mode (3476x2256, 120 Hz, 2x) on 2026-12-13. Other GNOME-only panels missing in Budgie: color (covered by colord + `aurora-color`), privacy (partly in the lock panel), search (Budgie menu), wellbeing (partly usage panel), online-accounts, wacom (no hardware); bluetooth/about/system/users exist under Budgie names (wifi, info-overview, user-accounts).
