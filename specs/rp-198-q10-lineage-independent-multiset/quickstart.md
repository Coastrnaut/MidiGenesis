# Quickstart: validate RP-198

From the worktree root in Git Bash (Q = docs/lab/research-review-audit/agents-1210b/q9-q11).

1. `ls Q/q10-rule.md Q/q10-cases.md`.
2. `sha256sum Q/q10-rule.md Q/q10-cases.md` equals status.md.
3. `grep -c "^## " Q/q10-rule.md` = 10.
4. Rows: `grep -c "^| Q10-B" Q/q10-cases.md` = 13; R7 variant rows present for R7-1 .. R7-7.
5. Cause counts: model >= 2, instrument >= 2, ambiguous >= 2 (count table in q10-cases.md).
6. Consistency: every row with cause "none" has Q10 = 1, every other row Q10 = 0 (scripted check in status.md).
7. Design quote: `grep -n "Five origins" docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.5.md` = 1 line.
8. Checklists: `grep -c "\- \[ \]" specs/rp-198-q10-lineage-independent-multiset/checklists/*.md` = 0 each.
