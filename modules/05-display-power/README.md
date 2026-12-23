# 05 Display and Power

Brightness keys reach a truly off screen (`aurora-brightness-off.py` uses Mutter `PowerSaveMode`), real power saver (`tuned-ppd`), and 80% battery cap.

## Install

Run `bash modules/05-display-power/install.sh` (asks for sudo):

1. `brightnessoff/install.sh`: enables `aurora-brightness-off.service` (panel off at brightness 0, wakes on brightness up via Mutter `PowerSaveMode`).
2. Swaps `power-profiles-daemon` for `tuned-ppd` (stock daemon is a no-op on Apple Silicon; `tuned-ppd` caps P-core boost in Power Saver).
3. Sets `/sys/class/power_supply/macsmc-battery/charge_control_end_threshold` to `80` (stored in SMC and reapplied by UPower).

## Depends on

- Module 00 only (GNOME Mutter session).

## Turn off

- Brightness off: `systemctl --user disable --now aurora-brightness-off.service`
- Power: `sudo dnf swap -y tuned-ppd power-profiles-daemon`
- Cap: write `100` to `/sys/class/power_supply/macsmc-battery/charge_control_end_threshold`

## Check

- Hold brightness-down: screen goes fully black at the bottom. Brightness-up brings it back.
- `tuned-adm active` shows active profile, and the power popup still works.
- Battery stops charging at 80%.
