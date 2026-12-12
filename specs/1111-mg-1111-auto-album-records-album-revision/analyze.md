# Analysis: MG-1111 (speckit-analyze, 2026-12-12)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| U1 | Underspecification | LOW | tasks.md T002 | "studio branches / branch list command": the command is `studio branch list` (id and name per branch). | Accepted; T002 uses `studio branch list`. |
| C1 | Coverage | LOW | spec FR-005 | `album export` (writes files) is listed among readers but not exercised by the CLI test; it reads the head through the same `chosenAlbum` path as `album check`/`duplicates`. | Accepted (same read path, tested twice). |
| F1 | Inconsistency | LOW | plan Source Code | plan lists tests/evidence/entries/test_entries.cpp "or e32 case"; tasks put the replay block in tests/r6/e32/test_e32.cpp (research.r6_e32) per SC-004. | Accepted; tasks and SC-004 govern. |

Coverage: FR-001 T002/T004/T005; FR-002 T004/T005/T006; FR-003 T004/T005; FR-004 T002/T004 (main unchanged, guard untouched, existing suites in T011); FR-005 T002/T006; FR-006 T007-T010; FR-007 T002/T011. SC-001 T002; SC-002 T002; SC-003 T011; SC-004 T007/T010/T011. 100% FR and SC coverage. Constitution: no conflict (album write is the owner-approved exception noted in plan). 0 critical, 0 high, 0 medium, 3 low.
