# MG-1878 evidence (slot 6, 2026-12-22)

- Build: `mg_core_tests` Release (agent-ninja-release, -j 5, build token), first compile clean.
- Own test: `ctest -R "^backlog\.cap_0352\.ac01_show_brief_adherence_constraint_load$"` passed (`adherence_load_check: OK`).
- Rows on the authored inputs (D minor 120 4/4 plan; briefs with 1, 2, 2 and 3 given fields): load 1 given 1 passed 1;
  load 2 songs 2 given 4 passed 2 all-passed 0 rate 0.5; load 3 given 3 passed 3; totals 8/6 rate 0.75; index 4 skipped.
- Load 0 rate null; a report without a brief is read from score_vs_plan; no inputs give no rows; second run byte-identical.
- Planted fault caught: a single pooled row fails the row check ("planted single-row report caught").
- Area run: `adherence|cap_0352` 10 of 10 passed. Interface index 0 defects; test honesty OK.
- No CLI/MCP surface, no golden change, no provider call.
