# Contributing

Contributions, bug reports, and improvements for running Aurora Fedora Remix on Apple Silicon MacBooks are welcome.

## Pull Request Workflow

1. Fork the repository and create a new branch from `main` for a single feature or fix (for example, `fix-swipe-direction` or `update-display-shim`).
2. Keep commits focused and use Plain Imperative style for commit messages and PR titles:
   - Start with a capitalized action verb (`Add`, `Fix`, `Update`, `Remove`, `Refactor`).
   - Keep subject lines under 50 characters with no trailing period.
3. Verify your changes locally before pushing:
   - Compile C shims: `gcc -shared -fPIC -O2 -Wall -Wextra -Werror budgie/nocapsosd/nocapsosd.c -o /tmp/nocapsosd.so`
   - Syntax-check shell scripts: `bash -n budgie/nocapsosd/install.sh patches/labwc/rollback.sh scripts/apply-gsettings.sh`
   - Syntax-check Python scripts: `python3 -m py_compile patches/labwc/aurora-swipe-binds`
4. Open a pull request against `main` describing what changed and how it was tested on hardware.
