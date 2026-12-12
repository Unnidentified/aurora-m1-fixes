# Setup Guide

All changes in this repository are designed to be reversible without reinstalling the OS.

## 1. Desktop Settings (`gsettings`)

Applies `Gruvbox-Mono` icons, `Pocillo-dark` GTK theme, `Adwaita Sans 11`, `1.046` text scaling, adaptive touchpad profile, and macOS-style `Super` shortcuts:

```sh
./scripts/apply-gsettings.sh
```

## 2. Caps Lock OSD Suppression (`nocapsosd`)

Builds `nocapsosd.so` into `~/.local/lib/` and writes the `BudgieDaemon` desktop autostart override into `~/.local/share/applications/`:

```sh
./budgie/nocapsosd/install.sh
```

Log out and back in for `budgie-daemon` to pick up the `LD_PRELOAD` override.

**Rollback:**
```sh
rm -f ~/.local/lib/nocapsosd.so ~/.local/share/applications/org.buddiesofbudgie.BudgieDaemon.desktop
```

## 3. Display Config Shim

For `3476x2256 @ 120Hz` at `2.0x` scale on the 14" M1 Pro panel:

```sh
install -Dm644 budgie/config/display-config-shim.toml ~/.config/budgie-desktop/display-config-shim.toml
```

## 4. Budgie `icon-tasklist` Patches (10.10.4)

Apply both patches to a `budgie-desktop` `v10.10.4` checkout, build with Meson/Ninja, and replace `libicontasklistapplet.so` (backing up the stock binary first):

```sh
git clone --depth 1 --branch v10.10.4 https://github.com/BuddiesOfBudgie/budgie-desktop.git /tmp/budgie-desktop
cd /tmp/budgie-desktop
git am /path/to/aurora-m1-fixes/patches/budgie-desktop/*.patch
meson setup build --prefix=/usr --buildtype=release
ninja -C build
sudo cp -a /usr/lib64/budgie-desktop/plugins/org.budgie-desktop.applet.icon-tasklist/libicontasklistapplet.so{,.bak}
sudo install -m755 build/src/panel/applets/icon-tasklist/libicontasklistapplet.so \
  /usr/lib64/budgie-desktop/plugins/org.budgie-desktop.applet.icon-tasklist/libicontasklistapplet.so
```

**Rollback:**
```sh
sudo dnf reinstall -y budgie-desktop
```

## 5. `labwc` 3-Finger Swipe Gestures

Apply `patches/labwc/pr3227-rebased-onto-0.20.3.patch` to `labwc` 0.20.3, build, and install to `/usr/local/bin/labwc`:

```sh
git clone --depth 1 --branch 0.20.3 https://github.com/labwc/labwc.git /tmp/labwc
cd /tmp/labwc
git apply /path/to/aurora-m1-fixes/patches/labwc/pr3227-rebased-onto-0.20.3.patch
meson setup build --prefix=/usr/local --buildtype=release
ninja -C build
sudo install -m755 build/src/labwc /usr/local/bin/labwc
```

Then run `patches/labwc/aurora-swipe-binds --watch &` from `~/.config/budgie-desktop/labwc/autostart` so swipe bindings survive `labwc-bridge` rewrites.

**Rollback:**
```sh
./patches/labwc/rollback.sh
```

## 6. GDM Login Screen Theme

```sh
sudo install -Dm644 gdm/00-aurora /etc/dconf/db/gdm.d/00-aurora
sudo dconf update
```
