# Analysis: MG-1713 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| C1 | Coverage | LOW | FR-005 | "goldens unchanged" rests on a search (no golden or test holds a single-message error or the hint sentence); not re-proved by a new test | Run `^mcp\.` and `^core\.mcp_` in T009 (interop goldens) |
| I1 | Inconsistency | LOW | tasks.md T002 | Spec scenario 2 (multi-issue validation keeps every line) has no explicit check | Add the invalid-arguments case to the error-once mode |

Coverage: FR-001 T001-T002; FR-002 T002 (after I1); FR-003 T006-T007; FR-004 T003-T005; FR-005 T009. 5 of 5 covered, 10 tasks.
Constitution: no conflict (no tool added; mg_mcp Qt-free; the AC-3 driver runs the Qt host only as a child). Critical 0.
I1 applied to tasks.md T002 right after this analysis.
