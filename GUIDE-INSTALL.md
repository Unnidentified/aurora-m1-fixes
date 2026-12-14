# Install Guide: Aurora Fedora on M1 Pro (GNOME Default + Budgie Fallback)

Exact path from a wiped disk to this setup. Follow in order. Shared system modules come first, followed by GNOME (default) and optional Budgie (fallback).

Machine: MacBook Pro 14-inch M1 Pro (`J314s`). System: Aurora Fedora Remix (Fedora 45 base, Asahi kernel).

## Step 1: Install Aurora Fedora (GNOME base)

1. Boot the Aurora installer from USB (`00-base-install`).
2. Pick **Aurora Fedora Remix** and the **GNOME** desktop profile.
3. Finish first boot, run system updates, and reboot once:

```sh
sudo dnf upgrade -y --refresh
sudo reboot
```

## Step 2: Clone this repo and unpack the backup zip

```sh
git clone https://github.com/Unnidentified/aurora-m1-fixes.git ~/Projects/aurora-m1-fixes
mkdir -p ~/Backups
# Unpack aurora-setup-2026-12-13.zip into ~/Backups/
# Result must be: ~/Backups/aurora-setup-2026-12-13/
export BACKUP_DIR="$HOME/Backups/aurora-setup-2026-12-13"
```

## Step 3: Shared system-wide modules (GNOME & Budgie)

Run in order (several need `sudo`):

```sh
cd ~/Projects/aurora-m1-fixes
bash modules/shared/install.sh
bash modules/02-appearance/install.sh
bash modules/04-touchpad/install.sh
bash modules/05-display-power/brightnessoff/install.sh
sudo dnf swap -y power-profiles-daemon tuned-ppd && sudo systemctl enable --now tuned-ppd
echo 80 | sudo tee /sys/class/power_supply/macsmc-battery/charge_control_end_threshold
bash modules/08-capture/install.sh    # provides linshot binary, icons, desktop entry
bash modules/09-apps/install.sh       # Brave Nightly + profile, Flatpaks, LocalSend
sudo aurora-speaker-upgrade           # module 10 audio tuning
```

> Note: `modules/08-capture/install.sh` also registers Budgie/labwc `aurora-screenshot-binds.service` (safely gated via `ExecCondition` so it stays inactive on GNOME). If you want the full `05-display-power/install.sh` (including Budgie's `aurora-displays`/`aurora-color`), run it after `01-core-session` in Step 5.

## Step 4: GNOME Desktop (Default)

```sh
bash modules/11-gnome-parity/install.sh
```

To make GNOME the default GDM session explicitly:

```sh
sudo tee /var/lib/AccountsService/users/"$USER" >/dev/null <<'EOF'
[User]
Session=gnome
SessionType=wayland
EOF
```

Log out and log back in to enter GNOME with full bottom-taskbar parity.

## Step 5: Optional Budgie Desktop Fallback

Only needed if you also want the Budgie + `labwc` fallback session at the GDM gear menu:

```sh
bash modules/01-core-session/install.sh
```

Log into **Budgie Desktop** once, then run the remaining Budgie-specific modules in order:

```sh
bash modules/03-keyboard/apply-gsettings.sh
bash modules/03-keyboard/repeat/install.sh
bash modules/03-keyboard/nocapsosd/install.sh
bash modules/03-keyboard/cmdclipboard/install.sh
bash modules/05-display-power/install.sh
bash modules/06-lock-sleep/install.sh
bash modules/07-osd-daemon/install.sh
bash modules/08-capture/install.sh
```

## Step 6: Prove it matches

Walk [RESTORE-CHECKLIST.md](RESTORE-CHECKLIST.md) for Shared, GNOME, and (if installed) Budgie checks.
