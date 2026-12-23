Aurora M1 Pro setup backup manifest. Updated 2026-12-23 on Aurora Fedora Remix 45.
MacBook Pro 14 inch M1 Pro (J314s). Kernel 7.3.0-58.fc45.aurora.aarch64.

HOW THE BACKUP PAIRS WITH THE REPO
- Repo: https://github.com/Unnidentified/aurora-m1-fixes
- Folder names match repo module names (00 to 11 plus shared).
- Repo holds steps, scripts, and custom source code. The backup folder holds machine-specific payloads those steps need.
- After unpacking, set BACKUP_DIR to the unpacked folder. Module installers copy from $BACKUP_DIR/<module>.
- Full steps: GUIDE-INSTALL.md in the repo. Short prompt: RESTORE-PROMPT.md.

PRIVATE DATA WARNING
- Folder 09-apps holds the full Brave profile: logins, cookies, history.
- Keep backups private. Never commit them to a git repo.

SYSTEM MODULES

00-base-install/
  Holds: nothing to copy. One note file only.
  Why: base install uses the Aurora installer plus the repo guide. No files needed.

shared/
  Holds: README.txt (notes static hostname 'aurora' and GRUB menu_auto_hide / grub-boot-success checks).
  Used by: repo module shared/install.sh.

02-appearance/
  Holds: Gruvbox-Mono/ (full icon theme with menu-artwork sync and t3code icon),
  macOS-cursor/ (black cursor theme), macOS-White/ (active white cursor theme),
  background (wallpaper image), gtk3-settings.ini and gtk4-settings.ini.
  Used by: repo module 02-appearance install (including install-t3code-icon.sh).

03-keyboard/
  Holds: xkb-gb (custom Apple British symbols, live copy).
  Used by: repo module 03-keyboard/apply-gsettings.sh (also shipped directly in repo at files/gb).

04-touchpad/
  Holds: maccurves/ (clean clone copy without .git: build script, patch, sources),
  99-maccurves.conf (scroll scale 0.25 + product834 scroll curve env),
  macos-scroll-scale.txt (system file value 0.082),
  click_strength.txt (pre-port backup in ~/Backups/trackpad-backup-2026-12-23/).
  Used by: repo module 04 install and aurora-trackpad restore.

05-display-power/
  Holds: Apple-Panel-fd0b0a06.icc (panel ICC profile for colord), README.txt.
  Why: aurora-brightness-off watcher is in the repo; only the ICC profile lives in backup.
  Used by: repo module 05 install.

08-capture/
  Holds: linshot (compiled binary), io.github.linshot.Linshot.desktop,
  icons/ (linshot.svg, linshot-tray-dark.svg, linshot-tray-light.svg).
  Used by: repo module 08 install (GNOME keybindings).

09-apps/
  Holds: BraveSoftware/ (full Brave profile, caches/Crash Reports/Singleton* locks removed),
  flatpak-apps.txt (app id list), mimeapps.list (default apps).
  Used by: repo module 09 install. Brave package comes from dnf, and relies on modules/shared static hostname 'aurora'.

10-audio/
  Holds: nothing to copy. One note file only.
  Why: speaker tuning is rebuilt per machine by the Aurora command in the repo module.

GNOME DESKTOP MODULE

11-gnome-parity/
  Holds: dconf-gnome.ini, extensions/ (dash-to-panel, appindicator, caffeine,
  aurora-cmd-clipboard, aurora-workspaces, aurora-panel-tweaks, aurora-app-menu),
  t3code.desktop, com.t3tools.T3Code.desktop.
  Used by: repo module 11 install.

LEFT OUT ON PURPOSE (and why)

1. ~/.cache and browser Cache folders: rebuild themselves.
2. ~/Pictures, ~/Downloads, ~/Documents: personal media, not setup.
3. /usr and /etc system files: come back with a fresh Aurora install plus dnf/repo installers.
4. T3 Code app files (~/.local/bin/t3code.AppImage etc): the app installs itself.
5. ~/Backups itself: a backup must not contain itself.
6. Wayland runtime sockets and session files in /run/user: created fresh at every login.
7. Trash, thumbnails, crash dumps: junk by definition.
8. Brave SingletonCookie, SingletonLock, SingletonSocket: session lock files recreated at launch.

RESTORE ORDER (short version)

1. Install Aurora Fedora with the GNOME profile (module 00 guide in repo).
2. Clone the repo. Set BACKUP_DIR to the backup folder.
3. Run modules/shared plus modules 02, 03, 04, 05, 08, 09, 10, and 11.
4. Walk RESTORE-CHECKLIST.md in the repo (via RESTORE-PROMPT.md).
