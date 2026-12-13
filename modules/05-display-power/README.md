# 05 Display and Power

Brightness keys reach a truly off screen, real power saver, 80% battery cap.

## Install

1. Brightness zero means off:

   ```sh
   bash modules/05-display-power/brightnessoff/install.sh
   ```

   Why: the panel driver maps brightness 0 to a minimum glow, not off. The watcher powers the output off at 0 and back on above 0 (DPMS, no modeset). Brightness-up from off wakes the panel.

2. Power profiles (needs sudo):

   ```sh
   sudo dnf swap -y power-profiles-daemon tuned-ppd
   sudo systemctl enable --now tuned-ppd
   ```

   The stock daemon does nothing on this hardware. tuned-ppd makes Power Saver real.

3. Battery cap at 80% (needs sudo, stored in the SMC and reapplied by UPower at boot):

   ```sh
   echo 80 | sudo tee /sys/class/power_supply/macsmc-battery/charge_control_end_threshold
   ```

## Depends on

- Module 01 for the session. The watcher itself is independent.

## Turn off

- Brightness: `systemctl --user disable --now aurora-brightness-off.service`
- Power: `sudo dnf swap -y tuned-ppd power-profiles-daemon`
- Cap: write 100 to the same sysfs file.

## Check

- Hold brightness-down: screen goes fully black at the bottom. Brightness-up brings it back.
- `tuned-adm active` shows powersave available, and the power popup still works.
- Battery stops charging at 80%.
