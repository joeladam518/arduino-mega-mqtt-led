---
paths:
  - "AGENTS.md"
  - "CLAUDE.md"
  - ".agents/**"
  - ".claude/**"
---

# Agent Files Rules

- **Edit sources in `.agents/` only**: `.claude/rules` and `.claude/skills` are symlinks to `../.agents/rules` and `../.agents/skills`. Never replace them with copies.
- **Keep `CLAUDE.md` minimal**: Start with `@AGENTS.md` and keep only Claude Code-specific notes below it.
- **Stay agent-agnostic**: Keep `AGENTS.md` and `.agents/` free of tool-specific instructions. Skill frontmatter uses only `name` and `description`.
- **Keep `AGENTS.md` concise**: Every line loads in every session. Put path-scoped constraints in `.agents/rules/` and multi-step procedures in `.agents/skills/`.
- **Keep indexes in sync**: When adding or renaming a rule or skill, update the lists in `AGENTS.md`.
