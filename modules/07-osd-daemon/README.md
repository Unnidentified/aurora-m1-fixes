# 07 OSD Daemon [Budgie Fallback Only]

Patched `budgie-daemon` with the volume/brightness toasts turned off, run as `aurora-budgie-daemon.service` (scoped to Budgie sessions via `ExecCondition`).

## Install

```sh
bash modules/07-osd-daemon/install.sh
```

The script installs `budgie-daemon`, `libgvc.so`, and `org.buddiesofbudgie.budgie-daemon.gschema.xml` from `$BACKUP_DIR/07-osd-daemon/` when present (falling back to building patch `0004`, upstream PR `BuddiesOfBudgie/budgie-desktop#1061`, from the fork branch if missing). It installs `aurora-budgie-daemon-launch.sh` and `aurora-budgie-daemon.service` (`Restart=always`), sets `show-osd=false`, and writes `Hidden=true` to `~/.local/share/applications/org.buddiesofbudgie.BudgieDaemon.desktop` so session autostart does not launch a duplicate copy.

The launcher discovers `WAYLAND_DISPLAY` and `XDG_SESSION_ID` at start (without a session id, `BrightnessManager` fails to connect to logind and idle dimming silently does nothing) and conditionally applies `~/.local/lib/nocapsosd.so` if module 03 `nocapsosd` is installed.

Never launch this daemon by hand with `setsid`/`nohup`: a manual launch inherits the launcher's cgroup and dies when that cgroup is cleaned up, taking `swayidle` and wallpaper redraw with it.

## Depends on

- Module 01 (session). Module 03 `nocapsosd` is optional and independent; running 03 before 07 is recommended.

## Turn off

```sh
gsettings set org.buddiesofbudgie.budgie-daemon show-osd true   # toasts back, no reinstall
systemctl --user disable --now aurora-budgie-daemon.service   # full rollback, stock daemon returns at next login
```

## Check

- Change volume or brightness: no popup appears.
- `systemctl --user status aurora-budgie-daemon` shows active, and `pgrep -a swayidle` shows `swayidle` as its child.
- Kill the daemon (`kill -9`): it restarts by itself within seconds, wallpaper stays.
