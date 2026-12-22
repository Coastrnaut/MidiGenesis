# Analysis: MG-2238 (2026-12-22)

| ID | Category | Severity | Summary | Resolution |
|----|----------|----------|---------|------------|
| I1 | Inconsistency | MEDIUM | FR-004 named validate and compile; contract and T006 also change lint | FR-004 now names lint too |
| C1 | Coverage | MEDIUM | `backlog.cap_0597.ac04_apply_fix_in_range_and_undo` passing on the range half alone could be read as AC-4 met | T012 prints the split and the ledger note states AC-4's undo half waits for the studio window split |
| U1 | Underspecification | LOW | other `printDiagnostics` callers without source text were not covered | T002b passes empty text there (output unchanged) |

Coverage: FR-001 (T003, T005), FR-001a (T004), FR-002 (T002, T007), FR-003 (T002, T007), FR-004 (T006, T008), FR-005 (T009-T011),
FR-006 (T009, T011, T013), FR-007 (T012), FR-008 (formatDiagnostic untouched, T013); SC-001 (T005), SC-002 (T007), SC-003
(T011, T013), SC-004 (T012). 16 tasks. Constitution: Qt-free core, offline, no grammar change: no conflict. Critical: 0.
Open after fixes: 0. Rulings still needed (not blockers for the planned parts): role table rows; quotes in AI-facing text.
