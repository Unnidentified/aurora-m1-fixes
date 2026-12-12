# Agent Guidelines

## Build & Verification Commands

Run these checks locally before committing changes:

- **Compile C shim:**
  ```sh
  gcc -shared -fPIC -O2 -Wall -Wextra -Werror budgie/nocapsosd/nocapsosd.c -o /tmp/nocapsosd.so
  ```
- **Shell syntax & lint:**
  ```sh
  bash -n budgie/nocapsosd/install.sh patches/labwc/rollback.sh scripts/apply-gsettings.sh
  ```
- **Python syntax:**
  ```sh
  python3 -m py_compile patches/labwc/aurora-swipe-binds
  ```
- **Patch sanity check:**
  ```sh
  git apply --stat patches/budgie-desktop/*.patch patches/labwc/pr3227-rebased-onto-0.20.3.patch
  ```

## Git & Pull Request Workflow

- **One PR per task:** Never commit directly to `main`. Create one branch per feature or bug fix (e.g., `add-theme-palettes`, `fix-scroll-jitter`), never one branch per file.
- **Plain Imperative style:** Start feature/fix commits and PR titles with a capitalized action verb (`Add`, `Fix`, `Update`, `Remove`, `Refactor`). Keep them under 50 characters with no trailing period, and never add `Co-Authored-By` or AI trailers.
- **Branch sync merges:** Only use `Merge main into <branch>` (or `Merge #<pr> into <branch>`) when pulling upstream changes into an active branch. Never guess a PR number for a new PR title.
- **Clean up before merging:** You can make messy checkpoint commits while iterating on the branch, but rewrite them before opening the PR:
  1. Run `git reset $(git merge-base main HEAD)` to clear intermediate commits while keeping all edits in the working directory.
  2. Stage and commit the files in 1 to 3 logical groups by component or layer (for example, state/logic in one commit and UI in another) so each modified file shows a tailored commit message.
- **Standard merge commits:** Push the branch, open a PR whose title summarizes the whole task in Plain Imperative style, and merge it with `gh pr merge --merge --delete-branch` so GitHub automatically records the `Merge pull request #...` commit on `main`.
