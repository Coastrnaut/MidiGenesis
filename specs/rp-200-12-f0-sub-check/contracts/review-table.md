# Contract: F0 receipt review table

File: `docs/lab/research-review-audit/rp-200/f0-receipt-review.md`.

1. Section "Rows 1-12": one Markdown table, header exactly:
   `| # | Sub-check | Rule text (source) | Expected value | Predecessors | Reported state (b103 §4.3) | Receipt (path, commit, sha256) | Reviewer role | Reviewer | Verdict | Missing piece |`
2. Section "Row 13 (outside the 12)": same header, one row, MG-1096.
3. A counts line `Counts: PASS a / FAIL b / OPEN c of 12; row 13: <verdict>`.
4. A review log: one dated line per verdict change (row, old, new, reviewer, receipt sha256).
5. Writer cells in Reviewer read "to be done by a non-writer reviewer".
6. The header block states outcome-blind inputs and the writer's identity (role, not a reviewer).
