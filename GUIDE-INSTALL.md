# Install Guide: Aurora Fedora + Budgie on M1 Pro

Exact path from a wiped disk to this setup. Follow in order. No skipping.

Machine: MacBook Pro 14 inch M1 Pro (`J314s`). System: Aurora Fedora Remix (Fedora 45 base, Asahi kernel).

## Step 1: Install Aurora Fedora (GNOME base)

1. Boot the Aurora installer from USB.
2. Pick **Aurora Fedora Remix**.
3. Pick the **GNOME** desktop profile. There is no Budgie button in the installer. GNOME is only the base: it provides the correct kernel, display drivers, and GDM login screen.
4. Install normally. Create the user account with the same name as before if you want paths to match (`gefaaass` on the original machine), though installers also adapt paths for other usernames.
5. First boot: run updates and reboot once.

```sh
sudo dnf upgrade -y --refresh
sudo reboot
```

## Step 2: Clone this repo and unpack the backup zip

```sh
git clone https://github.com/Unnidentified/aurora-m1-fixes.git ~/Projects/aurora-m1-fixes
mkdir -p ~/Backups
# Unpack aurora-setup-2026-12-13.zip from Google Drive into ~/Backups/
# Result must be: ~/Backups/aurora-setup-2026-12-13/01-core-session/...
export BACKUP_DIR="$HOME/Backups/aurora-setup-2026-12-13"
```

## Step 3: Module 01 (Budgie session)

Run from a terminal in the GNOME session:

```sh
cd ~/Projects/aurora-m1-fixes
bash modules/01-core-session/install.sh
```

This installs the Budgie packages and build dependencies, builds the icon patches, builds the custom labwc, installs `aurora-swipe-binds` and `aurora-notch-margin`, copies the display shim, and restores settings plus labwc config from the zip.

Then log out. At the login screen, click the gear icon and pick **Budgie Desktop**. Log in.

## Step 4: Modules 02 to 10 (inside Budgie)

Run in number order. Each takes a few minutes. Several need sudo and will ask for the password.

```sh
bash modules/02-appearance/install.sh
bash modules/03-keyboard/apply-gsettings.sh
bash modules/03-keyboard/repeat/install.sh
bash modules/03-keyboard/nocapsosd/install.sh
bash modules/03-keyboard/cmdclipboard/install.sh
bash modules/04-touchpad/install.sh
bash modules/05-display-power/install.sh
bash modules/06-lock-sleep/install.sh
bash modules/07-osd-daemon/install.sh
bash modules/08-capture/install.sh
bash modules/09-apps/install.sh
```

Module 05 runs `brightnessoff`, installs `aurora-displays` + `aurora-color-daemon` + `aurora-ctm-helper`, swaps `power-profiles-daemon` for `tuned-ppd`, and sets the 80% battery cap.

Module 10 (audio) is one command:

```sh
sudo aurora-speaker-upgrade
```

Order notes:

- Module 03 `nocapsosd` should run before module 07. Both write the `BudgieDaemon` desktop entry. Module 07 wins, adds `Hidden=true`, and lets its service own `budgie-daemon` while preserving the `nocapsosd` preload when installed.
- Module 06 (`dbus-send`) must run before the daemon restart it asks for. Module 07 installs and starts its own daemon service, so running 06 then 07 in this order is correct.
- Module 08 Linshot binds merge into the same `custom-keybindings` list as module 03. Both installers preserve existing entries.

## Step 5: Log out and back in

Libinput, layout, and env settings apply at login. Log out of Budgie and back in once.

## Step 6: Prove it matches

Run through [RESTORE-CHECKLIST.md](RESTORE-CHECKLIST.md) in this repo and fix anything that fails before calling the rebuild done.
