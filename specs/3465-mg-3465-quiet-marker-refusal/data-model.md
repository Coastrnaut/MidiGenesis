# Data model: MG-3465

- **Quiet marker**: `<token dir>/QUIET`; optional first line (who and why). Presence is the only state.
- **Token dir**: GATE_TOKEN_DIR, else MG_BUILD_TOKEN_DIR, else `<main checkout>/.claude/worktrees/build-tokens`; OFF skips.
- **Gate actions**: run, prepare (start: refused under the marker); step (continues: not refused); commands (dry: not refused).
