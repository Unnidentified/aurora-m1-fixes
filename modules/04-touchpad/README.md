# 04 Touchpad

macOS feel trackpad through patched libinput (`maccurves` + M1 Pro ProductID 834 scroll curve) and full Force Touch / `Actuator_10` haptic replication (`aurora-force-touchd` + firmware waveform shaper): pointer curve, Product 834 scroll acceleration & momentum, click press/release strength & Gaussian softness, tone harmonics control, `MTForceFilter`, motion suppression, optional Deep Force Click & hold detents.

## Install

Run `bash modules/04-touchpad/install.sh` (asks for sudo for build dependencies and system libinput install). It automates all steps:

1. Install build dependencies (`git`, `meson`, `ninja-build`, `pkgconf-pkg-config`, `gcc`, `libinput-devel`, `libevdev-devel`, `systemd-devel`, `mtdev-devel`, `libwacom-devel`).
2. Copy `maccurves` from `$BACKUP_DIR/04-touchpad/maccurves/` (or clone upstream if absent) and run `bash build.sh install`. Re-run after any system `libinput` update.
3. Restore `/etc/libinput/macos-scroll-scale` (`0.082`) and `~/.config/environment.d/99-maccurves.conf` (`LIBINPUT_TOUCHPAD_PALM=stock`, `LIBINPUT_TOUCHPAD_SCROLL_SCALE=0.25`, `LIBINPUT_TOUCHPAD_SCROLL_CURVE=product834`, `LIBINPUT_TOUCHPAD_SCROLL_SLIDER=0.3125`).
4. Compile & install `/usr/local/bin/aurora-force-touchd`, `/etc/systemd/system/aurora-force-touch.service`, `/etc/systemd/system/aurora-trackpad-boot.service`, `/usr/lib/systemd/system-sleep/aurora-trackpad`, `/etc/udev/rules.d/99-aurora-force-touch.rules`, and `/etc/libinput/local-overrides.quirks`.
5. Install the live configurator (`aurora-trackpad`, `aurora-trackpad-helper`, Polkit policy, and **Trackpad Settings** desktop launcher).
6. Apply `apply-gsettings.sh`, then log out and back in.

## Configurator & Ported Internals

Launch **Trackpad Settings** (`aurora-trackpad`) for live control across four tabs plus a persistent bottom status and preview bar (`Press`, `Lift`, `Tap`, `Deep`, `Detent`):

- **Haptics**: Save, switch, update, rename, and delete custom user presets (`~/.config/aurora-trackpad/presets.json`, storing haptics, force thresholds, GNOME pointer settings, and `99-maccurves.conf` env values) plus quick `Actuator_10` starter profiles. Switch seamlessly between **Firmware** (`0x22` / `0x23` waveform shaping) and **Host Mode** (`0x21 = 1` + `0x53` over `aurora-force-touchd`). Tune press/lift strength, lift ratio lock, and tone harmonics, with softness and 3-tone partial frequencies tucked under **Advanced Waveform Shaping**.
- **Force Touch**: Adaptive light/dark live cairo force meter telemetry (`ABS_MT_PRESSURE` + filtered force), `MTForceFilter` smoothing, independent press/release hysteresis thresholds, cooldown, motion & scroll click suppression, Stage 2 Deep Force Click (`KEY_FORCE_CLICK`), and `ActuateDetents`.
- **Pointer & Scroll**: Live GNOME speed/gestures + ProductID 834 `HIDScrollAccelerationTable` (`LIBINPUT_TOUCHPAD_SCROLL_CURVE=product834`, index `0.3125`) and `maccurves` palm rules.
- **System**: Live readback of HID reports (`0x21`, `0x22`, `0x23`), sysfs `click_strength`, systemd status, and one-click restore of `/home/gefaaass/Backups/trackpad-backup-2026-12-23`.

## Haptic Tuning

`hid-apple-mtp-haptic` exposes `/sys/bus/hid/drivers/hid-apple-mtp-haptic/*/click_strength` (`<press>,<release>`, `1`-`255`, or `0,0` for Apple firmware default `35,19`):

- Current setting: **`6,3`** (~17% of factory strength, very light but clearly noticeable click/release).
- Increase or decrease dynamically without rebooting (both numbers must be `1`-`255`, or `0,0` to reset):
  ```sh
  echo 8,4 | sudo tee /sys/bus/hid/drivers/hid-apple-mtp-haptic/*/click_strength
  ```
- Re-run `bash build.sh install` in `~/Projects/maccurves` after any system `libinput` RPM update (the compositor loads the replacement on next login).

## Decision record

Omarchy Trackpad Plus was evaluated and rejected for this machine: it needs Hyprland/Omarchy/Quickshell and applies curves through Hyprland. Custom curves on GNOME Wayland exist inside patched libinput, which is what `maccurves` does.

## Depends on

- Module 00 only. No other module needs it.

## Turn off

```sh
cd ~/Projects/maccurves && bash build.sh restore
sudo dnf reinstall -y libinput
sudo systemctl disable --now aurora-force-touch.service aurora-trackpad-boot.service || true
sudo rm -f /etc/modprobe.d/apple-trackpad-haptics.conf /etc/udev/rules.d/99-apple-trackpad-haptics.rules /etc/udev/rules.d/99-aurora-force-touch.rules
sudo rm -f /etc/systemd/system/aurora-force-touch.service /etc/systemd/system/aurora-trackpad-boot.service /usr/lib/systemd/system-sleep/aurora-trackpad /etc/libinput/local-overrides.quirks
sudo rm -f /usr/local/bin/aurora-trackpad /usr/local/bin/aurora-trackpad-helper /usr/local/bin/aurora-force-touchd
sudo rm -rf /etc/aurora-trackpad
sudo rm -f /usr/share/polkit-1/actions/org.aurora.trackpad.policy /usr/share/applications/org.aurora.Trackpad.desktop
sudo udevadm control --reload-rules
echo 0,0 | sudo tee /sys/bus/hid/drivers/hid-apple-mtp-haptic/*/click_strength >/dev/null
rm -f ~/.config/environment.d/99-maccurves.conf
```

## Check

- Pointer feels mac-like (slow moves fine, fast moves travel far).
- Scroll in Files is not crawling. Two-finger swipe back in Brave triggers in one swipe.
