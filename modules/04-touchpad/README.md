# 04 Touchpad [Shared — GNOME & Budgie]

macOS feel trackpad through patched libinput (maccurves) and light Force Touch haptics (`hid_magicmouse`): pointer curve, scroll curve, momentum, softer click vibration.

## Install

Run `bash modules/04-touchpad/install.sh` (asks for sudo for build dependencies and system libinput install). It automates all steps:

1. Install build dependencies (`git`, `meson`, `ninja-build`, `pkgconf-pkg-config`, `gcc`, `libinput-devel`, `libevdev-devel`, `systemd-devel`, `mtdev-devel`, `libwacom-devel`).
2. Copy `maccurves` from `$BACKUP_DIR/04-touchpad/maccurves/` (or clone upstream if absent) and run `bash build.sh install`. Re-run after any system `libinput` update.
3. Restore `/etc/libinput/macos-scroll-scale` (`0.082`) and `~/.config/environment.d/99-maccurves.conf` (`LIBINPUT_TOUCHPAD_PALM=stock`, `LIBINPUT_TOUCHPAD_SCROLL_SCALE=0.25`, which overrides the system file).
4. Install `/etc/modprobe.d/apple-trackpad-haptics.conf` and `/etc/udev/rules.d/99-apple-trackpad-haptics.rules` (`haptic_click_level=light`, `haptic_press=Y`) and apply them live to `/sys/module/hid_magicmouse/parameters/`.
5. Apply `apply-gsettings.sh`, then log out and back in.

## Haptic Tuning

`hid_magicmouse` exposes `/sys/module/hid_magicmouse/parameters/`:

- `haptic_click_level`: `light` (set here), `medium` (firmware default), or `firm`. Requires `haptic_press=Y` so the driver plays scaled click waveforms instead of fixed firmware clicks.
- `haptic_strength` (`1`-`255`, `0` = level preset): override press/release vibration strength directly if `light` is still too strong (try `20`-`30`) or too weak.
- `haptic_softness` (`1`-`255`, `0` = firmware default): override waveform softness.

## Decision record

Omarchy Trackpad Plus was evaluated and rejected for this machine: it needs Hyprland/Omarchy/Quickshell and applies curves through Hyprland, but `labwc` only exposes adaptive/flat plus speed. Custom curves on `labwc` exist only inside patched libinput, which is what `maccurves` does.

## Depends on

- Module 00 only. No other module needs it.

## Turn off

```sh
cd ~/Projects/maccurves && bash build.sh restore
sudo dnf reinstall -y libinput
sudo rm -f /etc/modprobe.d/apple-trackpad-haptics.conf /etc/udev/rules.d/99-apple-trackpad-haptics.rules
sudo udevadm control --reload-rules
printf '%s' N | sudo tee /sys/module/hid_magicmouse/parameters/haptic_press >/dev/null
printf '%s' medium | sudo tee /sys/module/hid_magicmouse/parameters/haptic_click_level >/dev/null
rm -f ~/.config/environment.d/99-maccurves.conf
```

## Check

- Pointer feels mac-like (slow moves fine, fast moves travel far).
- Scroll in Files is not crawling. Two-finger swipe back in Brave triggers in one swipe.
