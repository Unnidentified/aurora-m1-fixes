# Agent Guidelines

This repo rebuilds one exact machine: Aurora Fedora Remix 45 (`aarch64`), GNOME Shell 51, MacBook Pro 14-inch M1 Pro (`J314s`).

## Start here

1. Read `GUIDE-INSTALL.md` end to end before touching anything.
2. Work module by module in number order. Each module README states its dependencies.
3. `BACKUP_DIR` points at the extracted backup folder. Its subfolders have the same names as `modules/`. Installers copy payloads from there. If a payload is missing, fall back to the upstream/repo path named in the module README and say so in your report.
4. Ask the user only for: sudo password (via secret prompt), a physical test (lid, keys, volume, trackpad feel), or a decision between options. Everything else, solve and verify yourself and show evidence (command output, screenshots, journal lines).

## Module rules

- One feature per module. A module must install, work, and verify on its own. No module may silently require another: state dependencies in its README header.
- Every module has `README.md` (what, install, depends, turn off, check) and an idempotent `install.sh`. Re-running an installer must be safe.
- Machine-specific user files (profiles, binaries, dumps) live in the backup folder, never in this repo. This repo holds scripts, sources, patches, and small text configs only.
- If you change what the backup must contain, update `BACKUP-MANIFEST.md` in the same PR.
- Keep commits free of em dashes, en dashes, and emoji (enforced by `scripts/check-style.py`).

## Build and Verification Commands

Run these checks locally before committing changes:

```sh
python3 scripts/check-style.py
gcc -D_FORTIFY_SOURCE=3 -O2 -Wall -Wextra -Werror -pthread modules/04-touchpad/aurora-force-touchd.c -lm -o /tmp/aurora-force-touchd
find modules scripts -name '*.sh' -exec bash -n {} +
find modules scripts -name '*.sh' -print0 | xargs -0 shellcheck
find modules scripts -name '*.py' -exec python3 -m py_compile {} +
python3 -m py_compile modules/04-touchpad/aurora-trackpad modules/04-touchpad/aurora-trackpad-helper
git apply --stat modules/04-touchpad/patches/*.patch
```

Validate XML and JSON configs before pushing:

```sh
python3 -c "import json, xml.etree.ElementTree as ET; ET.parse('modules/04-touchpad/org.aurora.trackpad.policy'); ET.parse('modules/11-gnome-parity/aurora-cmd-clipboard@aurorasilicon.org/schemas/org.gnome.shell.extensions.aurora-cmd-clipboard.gschema.xml'); ET.parse('modules/11-gnome-parity/aurora-app-menu@aurorasilicon.org/schemas/org.gnome.shell.extensions.aurora-app-menu.gschema.xml'); ET.parse('modules/02-appearance/icons/t3code.svg'); json.load(open('modules/11-gnome-parity/aurora-cmd-clipboard@aurorasilicon.org/metadata.json')); json.load(open('modules/11-gnome-parity/aurora-workspaces@aurorasilicon.org/metadata.json')); json.load(open('modules/11-gnome-parity/aurora-panel-tweaks@aurorasilicon.org/metadata.json')); json.load(open('modules/11-gnome-parity/aurora-app-menu@aurorasilicon.org/metadata.json'))"
```

Hardware verification beats unit checks on this repo: after any module change that touches the live system, prove it on the machine (screenshot, journal line, or service state) and note any part not manually tested.

## Git and Pull Request Workflow

Inherited from `Unnidentified/pathp`:

- Branch from `main` using `type/short-description` where `type` is one of `feat`, `fix`, `docs`, `chore`, `ci`, `refactor`, `test`.
- Keep one concern per branch and PR. Never commit directly to `main`.
- Format commit messages and PR titles as `type: description` (lowercase, no scope, no trailing period, no `(#123)` suffix). Keep most titles in the 30 to 55 character range before ` (#N)` and never add `Co-Authored-By` or AI trailers.
- Keep PR descriptions short and plain, a few lines. No section headers.
- Do not use em dashes, en dashes, or emoji in commit messages, docs, comments, or UI strings (CI rejects them).
- For visual changes, include before and after screenshots in the PR description.
- State what Aurora/GNOME/kernel version you tested on, or note clearly what was not manually tested on hardware.
- Keep version tags as plain dotted numbers without a `v` prefix, and keep release checksum files lowercase (`sha256sums.txt`).
- Merge PRs with standard merge commits (`gh pr merge --merge --delete-branch`) after CI passes.
