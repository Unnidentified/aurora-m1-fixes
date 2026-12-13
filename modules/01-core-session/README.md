# 01 Core Session

Budgie on labwc, patched icons, display mode, swipe gestures, and all settings.

## Install

1. Install Budgie (exact command used on the original machine):

   ```sh
   sudo dnf install -y budgie-desktop budgie-session budgie-control-center budgie-desktop-view budgie-desktop-defaults budgie-desktop-services budgie-display-configurator budgie-backgrounds f45-backgrounds-budgie desktop-backgrounds-budgie pocillo-gtk-theme gtklock pam_oo7 xdg-desktop-portal-wlr
   ```

2. Log out. At the login screen pick **Budgie Desktop**. Log in once so first-run files are created. Log out again.
3. Build and install the icon-tasklist patches (0001 to 0003 in `patches/`):

   ```sh
   git clone --depth 1 --branch v10.10.4 https://github.com/BuddiesOfBudgie/budgie-desktop.git /tmp/budgie-desktop
   cd /tmp/budgie-desktop
   git am "$REPO/modules/01-core-session/patches/"*.patch
   meson setup build --prefix=/usr --buildtype=release
   ninja -C build src/panel/applets/icon-tasklist/libicontasklistapplet.so
   sudo cp -a /usr/lib64/budgie-desktop/plugins/org.budgie-desktop.applet.icon-tasklist/libicontasklistapplet.so{,.bak}
   sudo install -m755 build/src/panel/applets/icon-tasklist/libicontasklistapplet.so /usr/lib64/budgie-desktop/plugins/org.budgie-desktop.applet.icon-tasklist/libicontasklistapplet.so
   ```

4. Build the custom labwc (3-finger swipes) and install the swipe watcher:

   ```sh
   git clone --depth 1 --branch 0.20.3 https://github.com/labwc/labwc.git /tmp/labwc
   cd /tmp/labwc
   git apply "$REPO/modules/01-core-session/labwc/pr3227-rebased-onto-0.20.3.patch"
   meson setup build --prefix=/usr/local --buildtype=release
   ninja -C build
   sudo install -m755 build/src/labwc /usr/local/bin/labwc
   sudo install -Dm755 "$REPO/modules/01-core-session/labwc/aurora-swipe-binds" /usr/local/bin/aurora-swipe-binds
   ```

   Rollback for labwc: `modules/01-core-session/labwc/rollback.sh`.

5. Copy the display shim, then restore settings and labwc config from the backup zip folder `01-core-session/`:

   ```sh
   install -Dm644 "$REPO/modules/01-core-session/files/display-config-shim.toml" ~/.config/budgie-desktop/display-config-shim.toml
   dconf load / < "$BACKUP_DIR/01-core-session/dconf-settings.ini"
   rsync -a "$BACKUP_DIR/01-core-session/labwc-config/" ~/.config/budgie-desktop/labwc/
   ```

   The autostart file in the zip copy already starts the swipe watcher and sets the mode. Do not copy `rc.xml.bak-*` files; they are old experiments.

## Depends on

- Module 00 only.

## Turn off

Skip this module only if you do not want Budgie. Rollback: `sudo dnf reinstall -y budgie-desktop`, delete `/usr/local/bin/labwc`.

## Check

- Login screen offers Budgie Desktop and it opens.
- Troubleshooting: if the panel and wallpaper stop updating and the journal shows repeated `Timeout was reached` lines from budgie-panel every 25 seconds, check `gvfsd-metadata` CPU (`ps aux | grep gvfsd-metadata`). That daemon can wedge spinning at high CPU and blocks every app asking for file metadata. Fix: `kill -9 <pid>`; systemd restarts a fresh copy within seconds and the panel recovers on its next cycle.
- Screen is 3476x2256 at 120 Hz, scale 2.0 (`wlr-randr`).
- Taskbar icons are sharp (not blurry) and stay beige after a theme flip.
- 3-finger swipe left/right changes workspace.
