# Specification Analysis Report: MG-1079 (2026-12-10)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Ambiguity | MEDIUM | spec FR-011a, plan Summary 2 | The combined-cap refusal already exists in the key ring as `keyring.combined_cap`; FR-001 also names `budget.over_combined` | At implement: keep `keyring.combined_cap` from the key-ring session, use `budget.over_combined` only for the tool's own pre-check before the session is reached; record in the converge pass |
| U1 | Underspecification | MEDIUM | tasks T007, SC-001 | The two-process trial in mock mode does not take `RingRunLock` (taken only for real runs), so it exercises `SpendLock` on the share spend file, not the ring lock | State this in the test comment; the ring lock itself keeps its existing test |
| U2 | Underspecification | MEDIUM | tasks T003, SC-005 | "Branch-base goldens" need outputs from before the change | Generate them with the unchanged code at T003 and check them in under `tests/fixtures/mg1079/` before T005 |
| C1 | Coverage | LOW | spec FR-012 | "No automatic repair" has no explicit test | Add an assertion in T015 that the AB stage makes no second request after `ab.truncated` (spy count) |
| I1 | Inconsistency | LOW | tasks phases | Phase order US6 before US4 while both P2 | Acceptable (independent); no change |

**Coverage summary**

| Requirement | Task IDs |
|-------------|----------|
| FR-001 | T006, T007, T009 |
| FR-002 | T006, T007, T008 |
| FR-003 | T007, T008 |
| FR-004 | T009, T011 |
| FR-005 | T010, T011 |
| FR-006 | T005 |
| FR-007 | T012, T013 |
| FR-008 | T004, T016, T017 |
| FR-009 | T018, T019, T022 |
| FR-010 | T018, T019, T022 |
| FR-011 | T020, T022 |
| FR-011a | T006 |
| FR-012 | T014, T015, T021 |
| FR-013 | T007-T022 |
| SC-001..007 | T007, T013, T015, T011, T003/T022, T025, T024 |

**Constitution alignment**: no conflict.

**Unmapped tasks**: none.

**Metrics**: 14 FR + 7 SC; 25 tasks; coverage 100%; ambiguity 1; duplication 0; critical 0.

**Next actions**: no critical or high findings; A1, U1, U2 and C1 are applied at implement and checked by converge.
