# Quickstart: validate RP-199

From the worktree root in Git Bash (Q = docs/lab/research-review-audit/agents-1210b/q9-q11).

1. `ls Q/q11-rule.md Q/q11-cases.md Q/q11-variant-record.md`.
2. `sha256sum Q/q11-rule.md Q/q11-cases.md` equals status.md.
3. `grep -c "^## " Q/q11-rule.md` = 10.
4. Required negatives present: missing result, truncated accepted answer, offline material (rows named in status.md).
5. Scripted check: every negative row has Q11 (A) = 0 and every positive row 1.
6. `grep -c "TBD\|TODO" Q/q11-*.md` = 0.
7. Checklists: `grep -c "\- \[ \]" specs/rp-199-q11-window-outcome-uniform/checklists/*.md` = 0 each.
