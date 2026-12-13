# 07 OSD Daemon

Patched budgie-daemon with the volume/brightness toasts turned off, run as a restarting service.

## Install

```sh
bash modules/07-osd-daemon/install.sh
```

The script builds the patched daemon from the fork branch (patch 0004, upstream PR BuddiesOfBudgie/budgie-desktop#1061), installs the binary, schema, libgvc, and a user service with `Restart=always`. It also sets `show-osd=false` and hides the session autostart entry so only the service runs the daemon. The service launches through a small wrapper that discovers the Wayland socket and the logind session id first: without a session id the daemon's BrightnessManager stays dead and idle dimming silently does nothing.

Order rule: run module 03 nocapsosd first. Both modules write the BudgieDaemon desktop entry. This module's version wins (it keeps the nocapsosd preload). Never launch this daemon by hand with setsid/nohup: a manual launch inherits the launcher's cgroup and dies when that cgroup is cleaned up, taking swayidle and wallpaper redraw with it. The service survives that by design.

## Depends on

- Module 01 (session). Module 03 nocapsosd first (see order rule above).

## Turn off

```sh
gsettings set org.buddiesofbudgie.budgie-daemon show-osd true   # toasts back, no reinstall
systemctl --user disable --now aurora-budgie-daemon.service   # full rollback, stock daemon returns at next login
```

## Check

- Change volume or brightness: no popup appears.
- `systemctl --user status aurora-budgie-daemon` shows active, and `pgrep swayidle` shows swayidle as its child.
- Kill the daemon (`kill -9`): it restarts by itself within seconds, wallpaper stays.
