Aurora M1 Pro setup backup. Made 2026-12-13 on Aurora Fedora Remix 45.
MacBook Pro 14 inch M1 Pro (J314s). Kernel 7.3.0-58.fc45.aurora.aarch64.

HOW THIS ZIP PAIRS WITH THE REPO
- Repo: https://github.com/Unnidentified/aurora-m1-fixes
- Folder names here match repo module names exactly (00 to 11 plus shared).
- Shared system-wide payloads/notes, GNOME payloads, and Budgie fallback payloads are strictly separated into their own folders.
- Repo holds steps, scripts, and custom source code. This zip holds the machine-specific payloads those steps need.
- After unpacking, set BACKUP_DIR to this unpacked folder. Module installers copy from $BACKUP_DIR/<module>.
- Full steps: GUIDE-INSTALL.md in the repo. Short prompt: RESTORE-PROMPT.txt in this zip.

PRIVATE DATA WARNING
- Folder 09-apps holds the full Brave profile: logins, cookies, history.
- Keep this zip private. Google Drive only. Never commit it to a git repo.

SHARED SYSTEM MODULES (GNOME & BUDGIE)

00-base-install/
  Holds: nothing to copy. One note file only.
  Why: base install uses the Aurora installer plus the repo guide. No files needed.

shared/
  Holds: README.txt (notes static hostname 'aurora' + GRUB menu_auto_hide / grub-boot-success checks).
  Used by: repo module shared/install.sh.

02-appearance/
  Holds: Gruvbox-Mono/ (full icon theme with menu-artwork sync and shared t3code icon),
  macOS-cursor/ (black cursor theme), macOS-White/ (active white cursor theme),
  background (wallpaper image), gtk3-settings.ini and gtk4-settings.ini.
  Used by: repo module 02-appearance install (including install-t3code-icon.sh).

04-touchpad/
  Holds: maccurves/ (clean clone copy without .git: build script, patch, sources),
  99-maccurves.conf (scroll scale 0.25 + palm stock env), macos-scroll-scale.txt (system file value 0.082).
  Used by: repo module 04 install.

05-display-power/
  Holds: Apple-Panel-fd0b0a06.icc (panel ICC profile for colord / Budgie Display Settings), README.txt.
  Why: shared aurora-brightness-off watcher and Budgie display/colour tools are built from repo sources;
  only the binary ICC profile lives in the backup.
  Used by: repo module 05 install.

08-capture/
  Holds: linshot (compiled binary 5.1 MB), io.github.linshot.Linshot.desktop,
  icons/ (linshot.svg, linshot-tray-dark.svg, linshot-tray-light.svg).
  Used by: shared across GNOME (module 11 binds) and Budgie (module 08 binds + watcher).

09-apps/
  Holds: BraveSoftware/ (full Brave profile, caches/Crash Reports/Singleton* locks removed), flatpak-apps.txt (app id list), mimeapps.list (default apps).
  Used by: repo module 09 install. Brave package itself comes from dnf (Brave nightly repo configured by module 09), and relies on modules/shared static hostname 'aurora'.

10-audio/
  Holds: nothing to copy. One note file only.
  Why: speaker tuning is rebuilt per machine by the Aurora command in the repo module.

GNOME DESKTOP MODULE (DEFAULT)

11-gnome-parity/
  Holds: GNOME-only payloads: dconf-gnome.ini, extensions/ (dash-to-panel, appindicator, caffeine, aurora-cmd-clipboard, aurora-workspaces, aurora-panel-tweaks, aurora-app-menu),
  t3code.desktop, com.t3tools.T3Code.desktop, org.buddiesofbudgie.DisplayConfig.desktop (GNOME hide override).
  Used by: repo module 11 install (GNOME 1:1 parity).

BUDGIE FALLBACK MODULES

01-core-session/
  Holds: dconf-settings.ini (Budgie desktop settings: panel pinned apps, shortcuts, Linshot binds),
  labwc-config/ (rc.xml, environment, autostart, menu.xml), display-config-shim.toml (live copy).
  Used by: repo module 01 install step 5.

03-keyboard/
  Holds: xkb-gb (custom Apple British symbols, live copy).
  Scripts that build the Budgie/labwc rest (repeat watcher, nocapsosd, Cmd+V helper) are in the repo module.
  Used by: repo module 03.

06-lock-sleep/
  Holds: dbus-send (wrapper script), dbus-tools/ (real binary + libdbus) for Budgie swayidle lock hooks.
  Used by: repo module 06 install.

07-osd-daemon/
  Holds: budgie-daemon (patched binary, show-osd toggle), libgvc.so (its library),
  aurora-budgie-daemon-launch.sh (session/Wayland discovery wrapper),
  aurora-budgie-daemon.service (reference unit, Budgie ExecCondition-gated), org.buddiesofbudgie.budgie-daemon.gschema.xml.
  Used by: repo module 07 install.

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
11. Brave SingletonCookie, SingletonLock, SingletonSocket: session lock files. Brave recreates them at launch (and auto-cleans dead locks safely once static hostname 'aurora' is set).

RESTORE ORDER (short version)

1. Install Aurora Fedora with the GNOME profile (module 00 guide in repo).
2. Clone the repo. Unpack this zip. Set BACKUP_DIR to the unpacked folder.
3. Run modules/shared plus shared modules (02, 04, 05 brightnessoff/power, 08, 09, 10) and module 11 (GNOME parity).
4. Optionally run Budgie fallback modules (01, 03, 05 displaycolor, 06, 07) per GUIDE-INSTALL.md.
5. Walk RESTORE-CHECKLIST.md in the repo (via RESTORE-PROMPT.md).
