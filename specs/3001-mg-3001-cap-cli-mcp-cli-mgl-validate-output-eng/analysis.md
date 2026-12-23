# Analysis: MG-3001

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| A1 | Coverage | MEDIUM | tasks.md regex, plan.md Tests, quickstart.md | `fixDuplicateName` (src/mgl/fixits.cpp:276) reads the message FR-004 changes; `core.r6_mgl_fixits_no_new_errors` also runs it but was not in the regex | Added `core.r6_mgl_fixits_no_new_errors` to all three |

Checked, no finding: every test in the regex exists (`unit.r6_mcp_validate_matches_cli` at tests/mcp/CMakeLists.txt:175,
`backlog.cap_0264.ac01_lint_summary_counts_match` at tests/mgl/CMakeLists.txt:672); no committed fixture or expected
output pins the text "duplicate harmonie" (searched tests/fixtures, tests/resources, tests/r6/mgl_parity); the
validation and lint diagnostics of one duplicate share a line (both use the item location; observed 6:9 and 6:1);
the MG-1723 summary test counts only `: error|warning|note` lines, so grouped skipped lines do not change its counts.

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T006, T002, T003, T005 |
| FR-002 | T005 (errors= equals error lines) |
| FR-003 | T008, T005 |
| FR-004 | T009, T005 (run mode) |
| FR-005 | T011 (diff check), regex guards |
| FR-006 | T004, T005 (planted mode), T010 |
| SC-001 | T005 run mode on T002 |
| SC-002 | T005 run mode |
| SC-003 | T005 planted mode |
| SC-004 | T011 |

Constitution: mg_core stays Qt-free; offline; no grammar, prompt template, metric row or CHART change. Requirements
10, tasks 11, coverage 100%, critical 0. Open after fixes: 0.
