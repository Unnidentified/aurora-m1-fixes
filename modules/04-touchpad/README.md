# 04 Touchpad

macOS feel trackpad through patched libinput (maccurves): pointer curve, scroll curve, momentum.

## Install

1. Build maccurves. The zip folder `04-touchpad/maccurves/` holds a clean copy of the clone used on the original machine. Without the zip, clone upstream instead (same result, needs network):

   ```sh
   cp -a "$BACKUP_DIR/04-touchpad/maccurves" ~/Projects/maccurves
   cd ~/Projects/maccurves
   bash build.sh install
   ```

   This patches and reinstalls the system libinput. Needs sudo during build. After a system libinput update, run the build again.

2. Scroll scale and palm setting (user env, wins over the system file):

   ```sh
   mkdir -p ~/.config/environment.d
   cp "$BACKUP_DIR/04-touchpad/99-maccurves.conf" ~/.config/environment.d/99-maccurves.conf
   ```

   Values: palm stock (mac rules off, by user request), scroll scale 0.25. The system file `/etc/libinput/macos-scroll-scale` holds 0.082 (Chromium-only tuning); the env value overrides it. 0.25 is the compromise: GTK apps about 3x faster than 0.082, Brave vertical faster, horizontal swipes reach the back/forward threshold sooner.

3. Touchpad gsettings fragment:

   ```sh
   bash modules/04-touchpad/apply-gsettings.sh
   ```

4. Log out and back in. Libinput reads these settings at device start.

## Decision record

Omarchy Trackpad Plus was evaluated and rejected for this machine: it needs Hyprland/Omarchy/Quickshell and applies curves through Hyprland, but labwc only exposes adaptive/flat plus speed. Custom curves on labwc exist only inside patched libinput, which is what maccurves does.

## Depends on

- Module 00 only. No other module needs it.

## Turn off

```sh
cd ~/Projects/maccurves && bash build.sh uninstall   # if the build script offers it
sudo dnf reinstall -y libinput
rm ~/.config/environment.d/99-maccurves.conf
```

## Check

- Pointer feels mac-like (slow moves fine, fast moves travel far).
- Scroll in Files is not crawling. Two-finger swipe back in Brave triggers in one swipe.
