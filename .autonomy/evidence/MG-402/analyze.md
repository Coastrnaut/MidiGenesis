# /speckit-analyze MG-402 (2026-12-01)

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| C1 | Coverage | MEDIUM | spec FR-008, tasks T004 | FR-008 names the transport state and running work, T004 checks only the song revision | Add a transport-state check (state and position unchanged by fold/unfold/resize) to T004 |
| U1 | Underspecification | LOW | contract critical table | Header controls of MG-397..MG-401 not yet named (not merged) | T001 records them after the merge (already planned) |
| I1 | Inconsistency | LOW | spec Assumptions vs MG-534 | 1280x720 (shell) vs 1280x800 (classic) | Documented as separate checks; no change |

Coverage: FR-001 T004,T008; FR-002 T004,T008; FR-003 T003,T009,T012; FR-004 T004,T009; FR-005 T004,T009,T010;
FR-006 T003,T006,T007; FR-007 T004,T007; FR-008 T004 (after C1). SC-001 T004; SC-002 T004; SC-003 T004; SC-004 T011;
SC-005 T014. Requirements 8 FR + 5 SC; tasks 14; coverage 100%; ambiguities 0; duplications 0; critical 0.
Constitution: no conflicts (core Qt-free, test-first, honest capture labelling).

Next: C1 fixed in tasks.md (T004 now also checks the transport state); proceed to /speckit-implement.
