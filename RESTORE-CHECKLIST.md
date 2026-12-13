# Restore Checklist

Run after all modules. Every line must pass.

## Base and session

1. Login screen offers Budgie Desktop; it opens without errors.
2. `wlr-randr` shows `3476x2256` at 120 Hz, scale 2.0.
3. Maximized windows stop cleanly below the notch (`aurora-notch-margin` keeps `top="43"` in `rc.xml`).
4. Wallpaper mountain photo shows. Lock screen and GDM use the dark theme.
5. `systemctl --user is-active aurora-budgie-daemon aurora-brightness-off aurora-repeat-watcher aurora-screenshot-binds aurora-color` prints `active` five times, and `systemctl is-active aurora-ctm tuned-ppd` prints `active` twice.

## Look and icons

6. Taskbar icons are sharp, beige, and match the menu style for Brave, Files, LocalSend, Text Editor, Terminal.
7. Flip the icon theme in settings and back: taskbar follows immediately, no manual toggle needed.

## Keyboard and touchpad

8. Shift+2 types `@`, Shift+3 types the pound sign, key left of 1 types the section sign.
9. Hold a letter: repeat starts after about half a second, then ticks slowly (about 12 per second).
10. Caps Lock shows no popup.
11. Cmd+C copies and Cmd+V (`Super+V`) pastes in a normal app and in the terminal (text appears, nothing runs).
12. Scroll in Files does not crawl. One two-finger swipe back works in Brave.
13. Three-finger swipe changes workspace.

## Display, power, lid, screen

14. Aurora Displays (`aurora-displays`) opens, reads `eDP-1` at `3476x2256` 120 Hz 2x, and Night Light / True Tone controls work.
15. Hold brightness-down: screen goes fully black. Brightness-up brings it back.
16. Change volume or brightness: no popup appears.
17. Close lid 15 seconds: machine sleeps, wake shows lock prompt. Unlock works.
18. Battery stops charging at 80%.

## Apps and capture

19. Brave opens with old profile (tabs, history, bookmarks). Spotify web plays sound.
20. `Super+Shift+4` opens Linshot region picker. `Super+Shift+3` captures full screen.
21. LocalSend transfer works with another device.
22. Internal speakers play sound (default sink `sgv2.voicing.j314` in `pactl info`).

## Repo state

23. `git status` in the repo is clean on `main`. Backup zip folders match module names in `modules/`.
