# 05 Display and Power [Shared Power & Brightness / Budgie Display & Colour]

Brightness keys reach a truly off screen (`aurora-brightness-off.py` adapts dynamically: Mutter `PowerSaveMode` on GNOME, `aurora-dpms` on Budgie/labwc), real power saver (`tuned-ppd`), and 80% battery cap (shared). Aurora Displays & colour daemon (`displaycolor/`, `OnlyShowIn=Budgie;`, `aurora-color.service` gated to Budgie) are for Budgie only since GNOME handles Displays and Night Light natively.

## Install

Run `bash modules/05-display-power/install.sh` (asks for sudo). It runs all pieces in order:

1. `brightnessoff/install.sh`: installs `gcc` / `wayland-devel` if missing, builds `aurora-dpms`, and enables `aurora-brightness-off.service` (DPMS off at brightness 0, wakes on brightness up).
2. `displaycolor/install.sh`: compiles `aurora-ctm-helper`, installs `aurora-displays`, `aurora-color-daemon`, `aurora-color-reset`, `org.aurora.display.gschema.xml`, desktop entries, `Apple-Panel-fd0b0a06.icc` from `$BACKUP_DIR/05-display-power/`, and enables `aurora-ctm.service` (system) + `aurora-color.service` (user).
3. Swaps `power-profiles-daemon` for `tuned-ppd` (stock daemon is a no-op on Apple Silicon; `tuned-ppd` caps P-core boost in Power Saver).
4. Sets `/sys/class/power_supply/macsmc-battery/charge_control_end_threshold` to `80` (stored in SMC and reapplied by UPower).

## Depends on

- Module 01 for the session (`org.buddiesofbudgie.Services` for `aurora-displays`, `labwc` for `aurora-dpms` and CTM).

## Turn off

- Brightness off: `systemctl --user disable --now aurora-brightness-off.service`
- Colour daemon: `systemctl --user disable --now aurora-color.service && sudo systemctl disable --now aurora-ctm.service`
- Power: `sudo dnf swap -y tuned-ppd power-profiles-daemon`
- Cap: write `100` to `/sys/class/power_supply/macsmc-battery/charge_control_end_threshold`

## Check

- Hold brightness-down: screen goes fully black at the bottom. Brightness-up brings it back.
- `aurora-displays` opens and shows `eDP-1` (`3476x2256`, 120 Hz, 2x) plus Night Light and True Tone tabs.
- `tuned-adm active` shows active profile, and the power popup still works.
- Battery stops charging at 80%.
