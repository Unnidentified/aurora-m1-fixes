# Restore Prompt

Copy everything inside the code box into a new chat. Fill the two paths first.

```text
Restore my Aurora M1 Pro setup from scratch. Follow GUIDE-INSTALL.md in this repo exactly, module by module in number order. Repo: https://github.com/Unnidentified/aurora-m1-fixes Backup folder: <PATH_TO_EXTRACTED_BACKUP_ZIP> Set BACKUP_DIR to that folder before running installers. Aurora Fedora GNOME base is already installed. Ask me only when sudo password or a physical test by hand is needed. Finish with RESTORE-CHECKLIST.md and report pass or fail per item.
```

# Restore Checklist

Run after all modules. Every line must pass.

## Base and session

1. Login screen offers Budgie Desktop; it opens without errors.
2. `wlr-randr` shows 3476x2256 at 120 Hz, scale 2.0.
3. Wallpaper mountain photo shows. Lock screen and GDM use the dark theme.
4. `systemctl --user is-active aurora-budgie-daemon aurora-brightness-off aurora-repeat-watcher` prints active three times.

## Look and icons

5. Taskbar icons are sharp, beige, and match the menu style for Brave, Files, LocalSend, Text Editor, Terminal.
6. Flip the icon theme in settings and back: taskbar follows immediately, no manual toggle needed.

## Keyboard and touchpad

7. Shift+2 types @, Shift+3 types the pound sign, key left of 1 types the section sign.
8. Hold a letter: repeat starts after about half a second, then ticks slowly (about 12 per second).
9. Caps Lock shows no popup.
10. Cmd+V pastes in a normal app and in the terminal (text appears, nothing runs).
11. Scroll in Files does not crawl. One two-finger swipe back works in Brave.
12. Three-finger swipe changes workspace.

## Power, lid, screen

13. Hold brightness-down: screen goes fully black. Brightness-up brings it back.
14. Change volume or brightness: no popup appears.
15. Close lid 15 seconds: machine sleeps, wake shows lock prompt. Unlock works.
16. Battery stops charging at 80%.

## Apps and capture

17. Brave opens with old profile (tabs, history, bookmarks). Spotify web plays sound.
18. Super+Shift+4 opens Linshot region picker. Super+Shift+3 captures full screen.
19. LocalSend transfer works with another device.
20. Internal speakers play sound (default sink `sgv2.voicing.j314` in `pactl info`).

## Repo state

21. `git status` in the repo is clean on main. Backup zip folders match module names in `modules/`.
