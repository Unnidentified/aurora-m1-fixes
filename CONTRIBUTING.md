# Contributing to aurora-m1-fixes

Thank you for helping improve this Aurora Fedora Remix M1 Pro setup. Please read [AGENTS.md](AGENTS.md) and [SECURITY.md](SECURITY.md) before changing code.

## Requirements

- Aurora Fedora Remix 45 (`aarch64`) with GNOME Shell for hardware verification.
- Python 3, `bash`, `shellcheck`, and `gcc` for local checks.

## Checking Locally

```bash
python3 scripts/check-style.py
find modules scripts -name '*.sh' -exec bash -n {} +
find modules scripts -name '*.sh' -print0 | xargs -0 shellcheck
find modules scripts -name '*.py' -exec python3 -m py_compile {} +
python3 -m py_compile modules/04-touchpad/aurora-trackpad modules/04-touchpad/aurora-trackpad-helper
gcc -D_FORTIFY_SOURCE=3 -O2 -Wall -Wextra -Werror -pthread modules/04-touchpad/aurora-force-touchd.c -lm -o /tmp/aurora-force-touchd
git apply --stat modules/04-touchpad/patches/*.patch
```

## Pull Requests and Commit Style

- Branch from `main` using `type/short-description` where `type` is one of `feat`, `fix`, `docs`, `chore`, `ci`, `refactor`, `test`.
- Keep one concern per branch and PR.
- Format commit messages and PR titles as `type: description` (lowercase, no scope, no trailing period, no `(#123)` suffix).
- Let commit and PR title lengths vary naturally with the change. Most titles should stay in the 30 to 55 character range before ` (#N)` so they remain readable in GitHub lists.
- Keep PR descriptions short and plain, a few lines. No section headers.
- Do not use em dashes, en dashes, or emoji in commit messages, docs, comments, or UI strings (CI rejects them).
- For visual changes, include before and after screenshots in the PR description.
- State what Aurora, GNOME, and kernel version you tested on, or note clearly what was not manually tested on hardware.
- If your change alters what the backup must contain, update `BACKUP-MANIFEST.md` in the same PR.

## Hard Constraints

- Never commit secrets, browser profiles, or machine-specific private dumps to this repository.
- Keep privileged writes behind `aurora-trackpad-helper` and its Polkit policy; never let the unprivileged GUI write `/etc/` or HID devices directly.
- Never overwrite `/boot/grub2/grub.cfg` without `/usr/lib/aurora/aurora-harden-grub`.
- Keep release tags as plain dotted numbers without a `v` prefix and release checksum files lowercase (`sha256sums.txt`).
