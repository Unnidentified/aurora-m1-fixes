# Install Guide: Aurora Fedora on M1 Pro (GNOME)

Exact path from a wiped disk to this setup. Follow in order.

Machine: MacBook Pro 14-inch M1 Pro (`J314s`). System: Aurora Fedora Remix (Fedora 45 base, Asahi kernel).

## Step 1: Install Aurora Fedora (GNOME base)

1. Boot the Aurora installer from USB (`00-base-install`).
2. Pick **Aurora Fedora Remix** and the **GNOME** desktop profile.
3. Finish first boot, run system updates, and reboot once:

```sh
sudo dnf upgrade -y --refresh
sudo reboot
```

## Step 2: Clone this repo and point `BACKUP_DIR`

```sh
git clone https://github.com/Unnidentified/aurora-m1-fixes.git ~/Projects/aurora-m1-fixes
export BACKUP_DIR="$HOME/Backups/aurora-setup-2026-12-13"
```

## Step 3: System modules

Run in order (several need `sudo`):

```sh
cd ~/Projects/aurora-m1-fixes
bash modules/shared/install.sh
bash modules/02-appearance/install.sh
bash modules/03-keyboard/apply-gsettings.sh
bash modules/04-touchpad/install.sh
bash modules/05-display-power/install.sh
bash modules/08-capture/install.sh
bash modules/09-apps/install.sh
sudo aurora-speaker-upgrade
```

## Step 4: GNOME Desktop

```sh
bash modules/11-gnome-parity/install.sh
```

Log out and log back in to enter GNOME with the full bottom-taskbar layout.

## Step 5: Prove it matches

Walk [RESTORE-CHECKLIST.md](RESTORE-CHECKLIST.md).
