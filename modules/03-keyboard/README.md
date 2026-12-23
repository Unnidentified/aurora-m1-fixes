# 03 Keyboard

British Apple XKB layout (`~/.config/xkb/symbols/gb`) and macOS key repeat timing for GNOME.

Cmd+C / Cmd+V clipboard mapping is handled natively by `modules/11-gnome-parity/aurora-cmd-clipboard@aurorasilicon.org`.

## Install

```sh
bash modules/03-keyboard/apply-gsettings.sh
```

## Depends on

- Module 00 only.

## Turn off

Reset input sources and repeat timing in GNOME Settings, and remove `~/.config/xkb/symbols/gb`.

## Check

- Shift+2 types `@`. Shift+3 types the pound sign. The key left of 1 types the section sign.
- Hold a letter: repeat starts after about 500 ms, then ticks about 12 times per second.
