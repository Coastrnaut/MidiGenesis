# /speckit-analyze MG-507 (2026-12-01)

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| C1 | Coverage | MEDIUM | spec SC-002; tasks T010 | "after reopening" needs a reopen step; the core check uses the memory store | Reopen via `WorkspaceService::open` on the same store in T010; real-file reopen is covered by the MG-511 SQLite journey |
| F1 | Inconsistency | LOW | plan "edit-path row" vs edit-paths operation set | Row operation must be `promoteCandidate` (allowed set) | T015 uses promoteCandidate |
| D1 | Constitution | LOW | plan (no Debug build in worktree) | Constitution V asks Debug+Release; owner speed rule 2026-11-30 moves Debug to the lead gate/CI | Documented; not a violation of the gate itself |

Coverage: FR-001..FR-008 and SC-001..SC-004 each map to at least one task (FR-001/003/004 -> T005-T008; FR-002 -> T006;
FR-005/006 -> T009-T010; FR-007 -> T011; FR-008 -> T012-T014; SC-004 -> T012). 16 tasks, coverage 100%, 0 critical,
0 high, 0 duplicates, 0 unresolved placeholders. Proceed to implement.
