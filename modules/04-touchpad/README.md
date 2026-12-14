# 04 Touchpad [Shared — GNOME & Budgie]

macOS feel trackpad through patched libinput (maccurves): pointer curve, scroll curve, momentum.

## Install

Run `bash modules/04-touchpad/install.sh` (asks for sudo for build dependencies and system libinput install). It automates all steps:

1. Install build dependencies (`git`, `meson`, `ninja-build`, `pkgconf-pkg-config`, `gcc`, `libinput-devel`, `libevdev-devel`, `systemd-devel`, `mtdev-devel`, `libwacom-devel`).
2. Copy `maccurves` from `$BACKUP_DIR/04-touchpad/maccurves/` (or clone upstream if absent) and run `bash build.sh install`. Re-run after any system `libinput` update.
3. Restore `/etc/libinput/macos-scroll-scale` (`0.082`) and `~/.config/environment.d/99-maccurves.conf` (`LIBINPUT_TOUCHPAD_PALM=stock`, `LIBINPUT_TOUCHPAD_SCROLL_SCALE=0.25`, which overrides the system file).
4. Apply `apply-gsettings.sh`, then log out and back in.

## Decision record

Omarchy Trackpad Plus was evaluated and rejected for this machine: it needs Hyprland/Omarchy/Quickshell and applies curves through Hyprland, but `labwc` only exposes adaptive/flat plus speed. Custom curves on `labwc` exist only inside patched libinput, which is what `maccurves` does.

## Depends on

- Module 00 only. No other module needs it.

## Turn off

```sh
cd ~/Projects/maccurves && bash build.sh restore
sudo dnf reinstall -y libinput
rm -f ~/.config/environment.d/99-maccurves.conf
```

## Check

- Pointer feels mac-like (slow moves fine, fast moves travel far).
- Scroll in Files is not crawling. Two-finger swipe back in Brave triggers in one swipe.
