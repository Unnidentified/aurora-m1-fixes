# Agent Guidelines

This repo rebuilds one exact machine: Aurora Fedora Remix 45, Budgie 10.10.4 on labwc, MacBook Pro 14 inch M1 Pro (`J314s`).

## Start here

1. Read `GUIDE-INSTALL.md` end to end before touching anything.
2. Work module by module in number order. Each module README states its dependencies. Do not reorder modules whose READMEs declare an order dependency (notably 03 nocapsosd before 07).
3. `BACKUP_DIR` points at the extracted backup zip folder. Its subfolders have the same names as `modules/`. Installers copy payloads from there. If a payload is missing, fall back to the upstream/repo path named in the module README and say so in your report.
4. Ask the user only for: sudo password, a physical test (lid, keys, volume), or a decision between options. Everything else, solve and verify yourself and show evidence (command output, screenshots, journal lines).

## Module rules

- One feature per module. A module must install, work, and verify on its own. No module may silently require another: state dependencies in its README header.
- Every module has `README.md` (what, install, depends, turn off, check) and an idempotent `install.sh`. Re-running an installer must be safe.
- Machine-specific user files (profiles, binaries, dumps) live in the backup zip, never in this repo. This repo holds scripts, sources, patches, and small text configs only.
- If you change what the zip must contain, update `BACKUP-MANIFEST.md` in the same PR and rebuild the zip.
- Never launch budgie-daemon by hand (setsid/nohup). It dies with the launcher's cgroup and takes swayidle and wallpaper with it. Module 07 owns it as a service.

## Build & Verification Commands

Run these checks locally before committing changes:

- **Shell syntax & lint (all modules):**
  ```sh
  find modules scripts -name '*.sh' -exec bash -n {} +
  find modules scripts -name '*.sh' -print0 | xargs -0 shellcheck
  ```
- **Python syntax:**
  ```sh
  find modules -name '*.py' -exec python3 -m py_compile {} +
  python3 -m py_compile \
    modules/01-core-session/labwc/aurora-swipe-binds \
    modules/01-core-session/labwc/aurora-notch-margin \
    modules/05-display-power/displaycolor/aurora-displays \
    modules/05-display-power/displaycolor/aurora-color-daemon \
    modules/05-display-power/displaycolor/aurora-color-reset
  ```
- **Compile C shims and helpers:**
  ```sh
  gcc -shared -fPIC -O2 -Wall -Wextra -Werror modules/03-keyboard/nocapsosd/nocapsosd.c -o /tmp/nocapsosd.so
  gcc -O2 -Wall -Wextra -Werror $(pkg-config --cflags libdrm) modules/05-display-power/displaycolor/aurora-ctm-helper.c $(pkg-config --libs libdrm) -lm -o /tmp/aurora-ctm-helper
  ```
- **Patch sanity check:**
  ```sh
  git apply --stat modules/01-core-session/patches/*.patch modules/07-osd-daemon/patches/*.patch modules/01-core-session/labwc/pr3227-rebased-onto-0.20.3.patch
  ```
- **Config validation:**
  ```sh
  python3 -c "import tomllib, xml.etree.ElementTree as ET; tomllib.load(open('modules/01-core-session/files/display-config-shim.toml', 'rb')); ET.parse('modules/05-display-power/displaycolor/org.aurora.display.gschema.xml')"
  ```

Hardware verification beats unit checks on this repo: after any module change that touches the live system, prove it on the machine (screenshot, journal line, or service state) and paste the evidence into the PR.

## Git & Pull Request Workflow

- **One PR per task:** Never commit directly to `main`. Create one branch per feature or bug fix (e.g., `add-theme-palettes`, `fix-scroll-jitter`), never one branch per file.
- **Plain Imperative style:** Start feature/fix commits and PR titles with a capitalized action verb (`Add`, `Fix`, `Update`, `Remove`, `Refactor`). Keep them under 50 characters with no trailing period, and never add `Co-Authored-By` or AI trailers.
- **Branch sync merges:** Only use `Merge main into <branch>` (or `Merge #<pr> into <branch>`) when pulling upstream changes into an active branch. Never guess a PR number for a new PR title.
- **Clean up before merging:** You can make messy checkpoint commits while iterating on the branch, but rewrite them before opening the PR:
  1. Run `git reset $(git merge-base main HEAD)` to clear intermediate commits while keeping all edits in the working directory.
  2. Stage and commit the files in 1 to 3 logical groups by component or layer (for example, state/logic in one commit and UI in another) so each modified file shows a tailored commit message.
- **Standard merge commits:** Push the branch, open a PR whose title summarizes the whole task in Plain Imperative style, and merge it with `gh pr merge --merge --delete-branch` so GitHub automatically records the `Merge pull request #...` commit on `main`.
