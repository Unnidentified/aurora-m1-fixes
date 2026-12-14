Aurora M1 Pro setup backup. Made 2026-12-13 on Aurora Fedora Remix 45.
MacBook Pro 14 inch M1 Pro (J314s). Kernel 7.3.0-58.fc45.aurora.aarch64.

HOW THIS ZIP PAIRS WITH THE REPO
- Repo: https://github.com/Unnidentified/aurora-m1-fixes
- Folder names here match repo module names exactly (00 to 11).
- Repo holds steps, scripts, and custom source code. This zip holds the machine-specific payloads those steps need.
- After unpacking, set BACKUP_DIR to this unpacked folder. Module installers copy from $BACKUP_DIR/<module>.
- Full steps: GUIDE-INSTALL.md in the repo. Short prompt: RESTORE-PROMPT.txt in this zip.

PRIVATE DATA WARNING
- Folder 09-apps holds the full Brave profile: logins, cookies, history.
- Keep this zip private. Google Drive only. Never commit it to a git repo.

MODULES

00-base-install/
  Holds: nothing to copy. One note file only.
  Why: base install uses the Aurora installer plus the repo guide. No files needed.

01-core-session/
  Holds: dconf-settings.ini (all desktop settings: panel pinned apps, shortcuts, Linshot binds),
  labwc-config/ (rc.xml, environment, autostart, menu.xml), display-config-shim.toml (live copy).
  Used by: repo module 01 install step 5.

02-appearance/
  Holds: Gruvbox-Mono/ (full icon theme with the menu-artwork sync already applied),
  macOS-cursor/ (black cursor theme), macOS-White/ (active white cursor theme),
  background (wallpaper image), gtk3-settings.ini and gtk4-settings.ini.
  Used by: repo module 02 install.

03-keyboard/
  Holds: xkb-gb (custom Apple British symbols, live copy).
  Scripts that build the rest (repeat watcher, nocapsosd, Cmd+V helper) are in the repo module.
  Used by: repo module 03 (copied to ~/.config/xkb/symbols/gb by apply-gsettings fragment).

04-touchpad/
  Holds: maccurves/ (clean clone copy without .git: build script, patch, sources),
  99-maccurves.conf (scroll scale 0.25 + palm stock env), macos-scroll-scale.txt (system file value 0.082).
  Used by: repo module 04 install.

05-display-power/
  Holds: Apple-Panel-fd0b0a06.icc (panel ICC profile for colord / Display Settings), README.txt.
  Why: brightnessoff, aurora-displays, and aurora-color/ctm are built/installed from repo sources;
  only the binary ICC profile lives in the backup.
  Used by: repo module 05 install.

06-lock-sleep/
  Holds: dbus-send (wrapper script), dbus-tools/ (real binary + libdbus).
  Why binaries: the installer can also download them, but the zip copy works offline and matches exactly.
  Used by: repo module 06 install.

07-osd-daemon/
  Holds: budgie-daemon (patched binary, show-osd toggle), libgvc.so (its library),
  aurora-budgie-daemon-launch.sh (session/Wayland discovery wrapper),
  aurora-budgie-daemon.service (reference unit), org.buddiesofbudgie.budgie-daemon.gschema.xml.
  Used by: repo module 07 install (copies prebuilt binary+lib+schema from backup when present, installs launcher+service from repo).

08-capture/
  Holds: linshot (compiled binary 5.1 MB), io.github.linshot.Linshot.desktop,
  icons/ (linshot.svg, linshot-tray-dark.svg, linshot-tray-light.svg).
  Why binary in zip: Linshot is not built from source in this setup. This exact binary is the one from the original machine.
  Used by: repo module 08 install (copy binary, icons, desktop entry + binds + watcher).

09-apps/
  Holds: BraveSoftware/ (full Brave profile, caches/Crash Reports/locks removed), flatpak-apps.txt (app id list), mimeapps.list (default apps).
  Used by: repo module 09 install. Brave package itself comes from dnf (Brave nightly repo configured by module 09), not the zip.

10-audio/
  Holds: nothing to copy. One note file only.
  Why: speaker tuning is rebuilt per machine by the Aurora command in the repo module.

11-gnome-parity/
  Holds: dconf-gnome.ini, extensions/ (dash-to-panel, appindicator, caffeine, aurora-cmd-clipboard, aurora-workspaces, aurora-panel-tweaks, aurora-app-menu),
  t3code.desktop, com.t3tools.T3Code.desktop, org.buddiesofbudgie.DisplayConfig.desktop (GNOME hide override),
  gated Budgie unit copies, and aurora-brightness-off.py.
  Used by: repo module 11 install (GNOME 1:1 parity + Budgie fallback isolation).

LEFT OUT ON PURPOSE (and why)

1. ~/.cache and browser Cache folders: rebuild themselves. Including them only bloats the zip.
2. ~/Pictures, ~/Downloads, ~/Documents: personal media, not setup. Copy separately if wanted.
3. /usr and /etc system files: come back with a fresh Aurora install plus dnf/repo installers in the guide. Names and commands are in module READMEs.
4. ~/.local/lib/budgie-iconfix.* : dead experiment from December, not loaded by anything now. Replaced by repo patches 0001-0003.
5. ~/.local/lib/libicontasklistapplet.custom-*.so : build artifact. Repo patches rebuild it.
6. T3 Code app files (~/.local/bin/t3code.AppImage etc): the app installs itself. Not setup data.
7. Other ~/Projects clones (Colloid, Tela, WhiteSur, monotile): theme experiments not used by this setup.
8. ~/Backups itself: a backup must not contain itself.
9. Wayland runtime sockets and session files in /run/user: created fresh at every login.
10. Trash, thumbnails, crash dumps: junk by definition.
11. Brave SingletonCookie, SingletonLock, SingletonSocket: session lock files. Brave recreates them at launch.

RESTORE ORDER (short version)

1. Install Aurora Fedora with the GNOME profile (module 00 guide in repo).
2. Clone the repo. Unpack this zip. Set BACKUP_DIR to the unpacked folder.
3. Run modules 01 to 10 in number order (repo GUIDE-INSTALL.md has exact steps).
4. Log out and back in. Walk RESTORE-CHECKLIST.md in the repo (via RESTORE-PROMPT.md).
