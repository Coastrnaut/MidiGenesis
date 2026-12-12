# MG-1153 converge record (2026-12-12, speckit-converge, code read on main db4cb7b6b, no build)

Outcome: 1 task appended (T018). Checked FR-001..007 (with FR-003a), SC-001..004, 3 stories, 5 edge cases, 17 tasks.

- Met: the command in `tools/evidence/token_bound.cpp`, 8 outcome fixtures with hand-computed margins and a byte-exact report
  (`tests/evidence/token_bound/check.cmake`), 11 refusal fixtures plus the missing option and the forbidden path (`refusals.cmake`).
- T018: the plan asks to repeat the column comparison before the gate once MG-1134 has a spec. It has one now, without these fields.
- The spec returns exit 5 for a failing row (MG-1023 exit table, lead decision 2026-12-10); the ledger acceptance still says rc 1.
- Gate record: run 20261212T070549Z at 5bb6d3c08, test-release.log: #2005 and #2006 passed.
