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

## Keyboard Parity (macOS)
- Layout: British (`xkb gb`, matching macOS `com.apple.keylayout.British` and the ISO keyboard), with custom symbols in `budgie/keyboard/gb` installed to `~/.config/xkb/symbols/gb`: stock xkb gb is the IBM UK layout (Shift+2 is a quote, section key is grave), Apple GB keycaps are Shift+2 @, Option+2 euro, the key left of 1 is section/plusminus. Karabiner on macOS was stock (no remapping), and Linux hid-apple defaults (no ctrl/cmd/opt swaps, `fnmode` auto) already match; Super is Cmd for the bridged shortcuts in `scripts/apply-gsettings.sh`.
- Key repeat: 500ms initial delay, then 83ms (12/s), matching macOS repeat timing. The labwc bridge does not sync GNOME repeat settings and drops `repeatRate`/`repeatDelay` from rc.xml on rewrite, so `budgie/keyboardrepeat/` runs a watcher that re-inserts them after each bridge write.
- Deliberate deviations: workspace switching stays on Super+Ctrl+arrow / Super+PageUp-Down (macOS uses plain Ctrl+arrow, which would break Ctrl+arrow word navigation in Linux editors; macOS word navigation is Cmd/Alt+arrow).

## Brightness Zero Means Off (`brightnessoff`)
- The `apple-panel-bl` driver maps brightness 0 to DAC 0, which the DCP firmware clamps to a minimum glow (Asahi `dcp_backlight.c` `calculate_dac`, `iDAC out of range` in the kernel log). `budgie/brightnessoff/install.sh` installs `aurora-dpms` (a small `wlr-output-power-management` client) plus a user service that powers the output off at brightness 0 and back on above 0, with no modeset in between. Pressing brightness-up from 0 wakes the panel at the first step.

## Touchpad Curves (`maccurves`)
- macOS-like pointer acceleration and momentum scrolling are handled separately by [NayamAmarshe/maccurves](https://github.com/NayamAmarshe/maccurves), which patches `libinput`.

## Screen Locking (`dbus-send` requirement)
- Budgie's screenlock silently disables swayidle (idle dim/lock, before-sleep gtklock) when `dbus-send` is absent; lid close then suspends without locking (journal: `dbus-send is not found for screenlocking`). Run `scripts/install-dbus-send.sh` for a user-local install, or `sudo dnf install dbus-tools` system-wide. Restart `budgie-daemon` afterwards.

## Browser DRM (Brave)
- Widevine CDM (`arm64`) is installed for protected media playback (such as Spotify web).
