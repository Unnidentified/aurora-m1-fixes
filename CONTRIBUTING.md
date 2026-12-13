# Contributing

Contributions, bug reports, and improvements for running Aurora Fedora Remix on Apple Silicon MacBooks are welcome.

## Pull Request Workflow

1. Fork the repository and create a new branch from `main` for a single feature or fix (for example, `fix-swipe-direction` or `update-display-shim`).
2. Keep commits focused and use Plain Imperative style for commit messages and PR titles:
   - Start with a capitalized action verb (`Add`, `Fix`, `Update`, `Remove`, `Refactor`).
   - Keep subject lines under 50 characters with no trailing period.
3. Verify your changes locally before pushing:
   - Compile C shims: `gcc -shared -fPIC -O2 -Wall -Wextra -Werror modules/03-keyboard/nocapsosd/nocapsosd.c -o /tmp/nocapsosd.so` and `gcc -O2 -Wall -Wextra -Werror $(pkg-config --cflags libdrm) modules/05-display-power/displaycolor/aurora-ctm-helper.c $(pkg-config --libs libdrm) -lm -o /tmp/aurora-ctm-helper`
   - Syntax-check shell scripts: `find modules scripts -name '*.sh' -exec bash -n {} +`
   - Syntax-check Python scripts: `find modules -name '*.py' -exec python3 -m py_compile {} +`
   - If your change alters what the backup zip must contain, update `BACKUP-MANIFEST.md` in the same PR.
4. Open a pull request against `main` describing what changed and how it was tested on hardware.
