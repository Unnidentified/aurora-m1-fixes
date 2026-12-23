# 04 Touchpad [Shared — GNOME & Budgie]

macOS feel trackpad through patched libinput (maccurves) and light Force Touch haptics (`hid_magicmouse`): pointer curve, scroll curve, momentum, softer click vibration.

## Install

Run `bash modules/04-touchpad/install.sh` (asks for sudo for build dependencies and system libinput install). It automates all steps:

1. Install build dependencies (`git`, `meson`, `ninja-build`, `pkgconf-pkg-config`, `gcc`, `libinput-devel`, `libevdev-devel`, `systemd-devel`, `mtdev-devel`, `libwacom-devel`).
2. Copy `maccurves` from `$BACKUP_DIR/04-touchpad/maccurves/` (or clone upstream if absent) and run `bash build.sh install`. Re-run after any system `libinput` update.
3. Restore `/etc/libinput/macos-scroll-scale` (`0.082`) and `~/.config/environment.d/99-maccurves.conf` (`LIBINPUT_TOUCHPAD_PALM=stock`, `LIBINPUT_TOUCHPAD_SCROLL_SCALE=0.25`, which overrides the system file).
4. Install `/etc/udev/rules.d/99-apple-trackpad-haptics.rules` (`click_strength=6,3` on `hid-apple-mtp-haptic`) and apply it live to `/sys/bus/hid/drivers/hid-apple-mtp-haptic/*/click_strength`.
5. Install the live mini configurator (`aurora-trackpad`, `aurora-trackpad-helper`, Polkit policy, and **Trackpad Settings** desktop launcher).
6. Apply `apply-gsettings.sh`, then log out and back in.

## Mini Configurator

Launch **Trackpad Settings** from the start menu (or run `aurora-trackpad`) to adjust live haptic `click_strength` (`press,release` sliders & presets with optional reboot persistence via `aurora-trackpad-helper` + Polkit), live GNOME pointer/scroll speed & gestures, and `99-maccurves.conf`.

## Haptic Tuning

`hid-apple-mtp-haptic` exposes `/sys/bus/hid/drivers/hid-apple-mtp-haptic/*/click_strength` (`<press>,<release>`, `1`-`255`, or `0,0` for Apple firmware default `35,19`):

- Current setting: **`6,3`** (~17% of factory strength, very light but clearly noticeable click/release).
- Increase or decrease dynamically without rebooting (both numbers must be `1`-`255`, or `0,0` to reset):
  ```sh
  echo 8,4 | sudo tee /sys/bus/hid/drivers/hid-apple-mtp-haptic/*/click_strength
  ```
- Re-run `bash build.sh install` in `~/Projects/maccurves` after any system `libinput` RPM update (the compositor loads the replacement on next login).

## Decision record

Omarchy Trackpad Plus was evaluated and rejected for this machine: it needs Hyprland/Omarchy/Quickshell and applies curves through Hyprland, but `labwc` only exposes adaptive/flat plus speed. Custom curves on `labwc` exist only inside patched libinput, which is what `maccurves` does.

## Depends on

- Module 00 only. No other module needs it.

## Turn off

```sh
cd ~/Projects/maccurves && bash build.sh restore
sudo dnf reinstall -y libinput
sudo rm -f /etc/modprobe.d/apple-trackpad-haptics.conf /etc/udev/rules.d/99-apple-trackpad-haptics.rules
sudo rm -f /usr/local/bin/aurora-trackpad /usr/local/bin/aurora-trackpad-helper
sudo rm -f /usr/share/polkit-1/actions/org.aurora.trackpad.policy /usr/share/applications/org.aurora.Trackpad.desktop
sudo udevadm control --reload-rules
echo 0,0 | sudo tee /sys/bus/hid/drivers/hid-apple-mtp-haptic/*/click_strength >/dev/null
rm -f ~/.config/environment.d/99-maccurves.conf
```

## Check

- Pointer feels mac-like (slow moves fine, fast moves travel far).
- Scroll in Files is not crawling. Two-finger swipe back in Brave triggers in one swipe.
