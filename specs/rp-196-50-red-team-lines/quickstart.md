# Quickstart: verify RP-196

1. Rows: count table rows whose first cell is 1..50 = 50; ids unique; annex rows F1..F13 = 13.
2. Dispositions: ACCEPT 43, ACCEPT WITH AMENDMENT 3, COUNTER 2, unscored 2.
3. Sections: for a sample row, `git show 0f22c0c34:docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.6.md`
   contains the `[v6: <id>` tag under each cited section heading.
4. PASS: every PASS cell is empty (or filled by a named reviewer with an evidence path); author entries = 0.
5. Counts section recomputes from the rows.
