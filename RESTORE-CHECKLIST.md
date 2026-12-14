# Restore Checklist

Run after install. Checks are grouped by Shared System, GNOME (default), and Budgie (fallback).

## Shared System (GNOME & Budgie)

1. `hostnamectl --static` returns `aurora` (and `hostname` matches `aurora` after Wi-Fi connects).
2. `sudo grub2-editenv list` shows `menu_auto_hide=1` and `saved_entry` pointing to the default kernel, with the fallback kernel entry preserved (`sudo grubby --info=ALL`), and `systemctl --user is-enabled grub-boot-success.timer` prints `enabled`.
3. Wallpaper mountain photo shows. Lock screen and GDM use the dark theme.
4. Shift+2 types `@`, Shift+3 types the pound sign, key left of 1 types the section sign.
5. Scroll in Files does not crawl. One two-finger swipe back works in Brave. Three-finger swipe changes workspace.
6. Battery stops charging at `80%`, `systemctl is-active tuned-ppd` prints `active`, and `systemctl --user is-active aurora-brightness-off` prints `active`.
7. Hold brightness-down until 0: screen goes fully black. Brightness-up brings it back.
8. Brave Origin Nightly opens cleanly without a profile lock dialog and with profile data (tabs, history, bookmarks) intact; Spotify web plays sound.
9. `Super+Shift+4` opens Linshot region picker cleanly; `Super+Shift+3` captures full screen.
10. LocalSend transfer works with another device.
11. Internal speakers play sound (default sink `sgv2.voicing.j314` in `pactl info`).

## GNOME Session (Default)

12. GDM logs into GNOME by default (`aurora-app-menu`, `aurora-workspaces`, `aurora-panel-tweaks`, `aurora-cmd-clipboard`, `dash-to-panel`, `appindicatorsupport`, and `caffeine` enabled; Budgie-only user services stay `inactive`).
13. Bottom-left `3x3` button (and `Super+A`) opens the compact category/search/footer popup instead of the full-screen app grid.
14. Bottom-left workspace rectangles are `56x36` sharp joined rectangles with thin vertical dividers, no top/bottom borders, no slide animation, and instant highlight updates.
15. Bottom-right tray items (Caffeine, 12h clock, Wi-Fi, battery percentage) have even spacing and no power-profile leaf icon.
16. T3 Code uses the beige Gruvbox-Mono `T3` icon in both the taskbar and app menu, and clicking its pinned icon focuses the running window.
17. Tapping `Control` alone opens the switcher; `Super+C` / `Super+V` copies and pastes in GUI apps and Terminal.

## Budgie Desktop Fallback (Optional)

18. Login screen gear menu still offers **Budgie Desktop** and it opens without errors.
19. `wlr-randr` shows `3476x2256` at 120 Hz, scale 2.0, and maximized windows stop below the notch (`top="43"` in `rc.xml`).
20. `systemctl --user is-active aurora-budgie-daemon aurora-repeat-watcher aurora-screenshot-binds aurora-color` prints `active` four times inside Budgie, and `systemctl is-active aurora-ctm` prints `active`.
21. Taskbar icons are sharp, beige, and stay themed after an icon theme flip; Caps Lock and volume/brightness keys show no OSD popup.
22. Close lid 15 seconds: machine suspends (`swayidle` + `gtklock`), wake shows lock prompt, unlock works.

## Repo & Backup State

23. `git status` in the repo is clean on `main`. Backup zip folders match module names in `modules/`.
