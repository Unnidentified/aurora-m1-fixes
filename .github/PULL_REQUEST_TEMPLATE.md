<!-- Short and plain, a few lines. No section headers. -->
<!-- State what Aurora/GNOME/kernel version you tested on, or what was not manually tested on hardware. -->
<!-- Attach before and after screenshots for visual changes. -->

- [ ] `python3 scripts/check-style.py` passes
- [ ] Shell scripts pass `bash -n` and `shellcheck`
- [ ] Python, JSON, XML, and patch checks pass
- [ ] `aurora-force-touchd.c` compiles cleanly with `-D_FORTIFY_SOURCE=3 -O2 -Wall -Wextra -Werror -pthread`
