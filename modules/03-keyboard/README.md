# 03 Keyboard

British Apple layout, macOS repeat speed, no Caps Lock popup, Cmd+V paste.

## Install

1. Layout, repeat timing, and Apple symbols:

   ```sh
   bash modules/03-keyboard/apply-gsettings.sh
   bash modules/03-keyboard/repeat/install.sh
   bash modules/03-keyboard/nocapsosd/install.sh
   bash modules/03-keyboard/cmdclipboard/install.sh
   ```

   Order note: run `nocapsosd` before module 07. Module 07 writes its own daemon desktop entry and must be the last one to write that file.

2. The repeat watcher is a user service. It re-inserts repeatRate/repeatDelay into labwc rc.xml after every bridge rewrite (the bridge drops them) and reloads labwc.

3. Cmd+V: installs the focus tracker and clipboard helper, and adds the Super+V bind via Gio (full paths in the custom-keybindings list). Super+C stays clear-notifications, so copy/cut helpers exist but are not bound.

## Depends on

- Module 01 (labwc-bridge syncs the binds and layout into labwc).

## Turn off

Each part is separate: skip `repeat/install.sh` for stock repeat, skip `nocapsosd/install.sh` to get the Caps Lock popup back, skip `cmdclipboard/install.sh` to lose Super+V paste.

## Check

- Shift+2 types @. Shift+3 types the pound sign. The key left of 1 types the section sign.
- Hold a letter: repeat starts after about half a second, then ticks about 12 times per second.
- Caps Lock shows no popup.
- Cmd+V pastes in a normal app and in the terminal (text appears, nothing runs).
