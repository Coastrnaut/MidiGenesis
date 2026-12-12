# MG-1092 converge record (2026-12-12, speckit-converge, code read on main db4cb7b6b, no build)

Outcome: converged, 0 findings; tasks.md unchanged. Checked FR-001..011, SC-001..006, 6 stories, 6 edge cases, 23 tasks.

- FR-001..003: `tests/reliability/fault-map.tsv`, `rel_fault_map.cpp` and the five files in `planted/`.
- FR-004..008: `rel_crash.cpp` (20 rounds, at least 15 with a file), `rel_race.cpp` (200 rounds per path), `rel_write.cpp`,
  `rel_malformed.cpp`, `rel_process.cpp`.
- FR-009: 11 cases and 2 map checks are registered in `tests/reliability/CMakeLists.txt`.
- FR-011: the one finding (F40-19, message without the path) was fixed by MG-1092b; the row is `covered` and `rel_write.cpp`
  has no exemption left. F40-18 (Windows junctions) stays a `gap` row with its reason and belongs to MG-1093.
- Every map row is still `pending` for review, as FR-003 and the Assumptions say.
- Gate record: run 20261212T070549Z at 5bb6d3c08, test-release.log: #1769..#1779, #1787, #1788 passed, none skipped.
