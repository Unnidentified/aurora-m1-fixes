# T3 theme + agent instructions (side-quest, not repo-related)

Carried from the macOS machine so the Linux setup can match it.
Tracked by issue #15.

- `ovx-theme-4507abd34286.json` — exported T3 theme "Gruvbox
  Material" (light base + full dark variant), verbatim copy of the
  Desktop export on the Mac (sha256
  `6c8734c4164a3da942855a3959a1e6fde99bcaf33d5e931d9917cba7481cc13b`).
  Apply: publish this JSON as themeId `ovx-theme-4507abd34286`, switch
  to it, set appearance Dark for the dark variant. Companion client
  settings from the Mac: appearanceContrast 85, diffColorScheme
  red-green, diffLayout stacked, diffFilesCollapsed true,
  diffIgnoreWhitespace true, browserDefaultAppearance system.
- `AGENTS.md` — the user's global agent instructions from the Mac
  (`~/.codex/AGENTS.md` there). Apply: install as the user-level
  agent instructions on Linux (copy to wherever your harness reads
  global instructions, e.g. `~/.codex/AGENTS.md` / `~/.claude/CLAUDE.md`),
  then follow it from then on.
