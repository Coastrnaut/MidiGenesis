# Quickstart: validate RP-197

Run from the worktree root in Git Bash.

1. Files exist: `ls docs/lab/research-review-audit/agents-1210b/q9-q11/q9-{rule,cases,fallback-record}.md`.
2. Hashes match status.md: `sha256sum docs/lab/research-review-audit/agents-1210b/q9-q11/q9-rule.md
   docs/lab/research-review-audit/agents-1210b/q9-q11/q9-cases.md` and compare with `status.md`.
3. Rule sections: `grep -c "^## " .../q9-rule.md` gives 14.
4. Branch coverage: the coverage table in q9-cases.md shows pass >= 1 and fail >= 1 for each of 12 branches.
5. No placeholders: `grep -c "TBD\|TODO" .../q9-*.md` gives 0 (blank owner cells are written as `(owner)` / `(Q9R)`).
6. Wording: `grep -ci "is original\|no copied material" .../q9-rule.md` counts only lines that forbid the claim.
7. Checklists: `grep -c "\- \[ \]" specs/rp-197-q9-reference-provenance-bounded/checklists/*.md` gives 0 per file.

Expected: all pass; blocked receipts (census, Q9R PASS, owner choice) listed in status.md.
