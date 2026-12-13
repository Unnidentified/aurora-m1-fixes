# Attributions

This repository packages patches, configuration overrides, and helper scripts for Aurora Fedora Remix on Apple Silicon. Upstream projects retain their respective licenses:

- **Budgie Desktop (`BuddiesOfBudgie/budgie-desktop`)**: [GPL-2.0 / LGPL-2.1](https://github.com/BuddiesOfBudgie/budgie-desktop). The patches in `modules/01-core-session/patches/` target `budgie-desktop` 10.10.4 and were submitted upstream in [PR #1059](https://github.com/BuddiesOfBudgie/budgie-desktop/pull/1059); `modules/07-osd-daemon/patches/` was submitted in [PR #1061](https://github.com/BuddiesOfBudgie/budgie-desktop/pull/1061).
- **labwc (`labwc/labwc`)**: [GPL-2.0](https://github.com/labwc/labwc). `modules/01-core-session/labwc/pr3227-rebased-onto-0.20.3.patch` is a rebase of labwc PR #3227 (touchpad swipe gesture bindings) onto labwc 0.20.3.
- **Aurora Fedora Remix / Asahi Linux**: Base OS, Apple Silicon kernel/DCP display stack, `aurora-speaker-upgrade`, and `speakerguardd-v2`.
- **maccurves**: [NayamAmarshe/maccurves](https://github.com/NayamAmarshe/maccurves) for macOS-like libinput touchpad acceleration and momentum scrolling.
- **Desktop Themes Referenced**: `Gruvbox-Mono` icons, `Pocillo-dark` GTK theme, `macOS` and `macOS-White` cursor themes, and `Adwaita Sans`.
- **Wallpaper**: Mountain photo (`docs/screenshots/wallpaper.jpg`) by Felicia Varzari on Unsplash (`felicia-varzari-rjJHzNOuCdU-unsplash.jpg`).
