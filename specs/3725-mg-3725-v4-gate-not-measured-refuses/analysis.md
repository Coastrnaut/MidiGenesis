# Specification Analysis Report: MG-3725 (after the research §25 update, 2026-12-19)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | LOW | spec US1 vs MG-3718 spec | MG-3718's spec text says "hook not measured"; that gated spec is not edited (frozen-spec rule). | FR-002 records the replacement; MG-3718's tests move with this feature. |
| C1 | Coverage | LOW | SC-002, T007 | The v1 165 identity is shown against recorded outputs, not a CTest. | Keep; T006 and T013 cover scoreTarget in the unit test. T007 compares with the remedy2 v1 165 outputs (MidiGenesis-tmp/chart2/remedy2-870bf129b1/out). |
| C2 | Coverage | LOW | SC-003 | The per-reason refusal counts come from the next §9 rerun, which research runs for the re-lock, not from this branch. | Keep as a research reading; the planted test (SC-001, SC-001a) carries acceptance here. |
| I2 | Inconsistency | LOW | tasks T007 text vs Dependencies | T007's text still names the combined §9 rerun record; the dependency line names the remedy2 outputs. | Both are recorded outputs of the same v1 165; either satisfies SC-002. |

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T005 |
| FR-002 | T003, T004 |
| FR-003 | T006, T007, T011, T013 |
| FR-004 | T005 |
| FR-005 | T008 |
| FR-006 | T005 (exit via CLI tests T004) |
| FR-007 | T010, T011, T013, T014 |
| FR-008 | T012, T013, T014 |
| SC-001, SC-001a | T005, T013 |
| SC-002 | T007 |
| SC-003 | research's rerun |

Constitution: no issues (Qt-free core, deterministic, honest reporting: no unmeasured gate passes unnamed; terms unknown in the parent named, not applied).
Metrics: 8 FR + 4 SC, 14 tasks, coverage 100%, 0 critical/high/medium, 4 low. Next action: implement.

## Re-analysis after research's ruling of 2026-12-20

| ID | Category | Severity | Location | Summary | Resolution |
|---|---|---|---|---|---|
| I1 | Inconsistency | LOW | plan.md:9-10 | "editGates keep building their gate tables as today" predated the ruling | Fixed: notes the case-b exception |

| Requirement | Tasks |
|---|---|
| FR-003 (amended) | T016, T019 |
| FR-009 | T018, T020 |
| FR-010 | T017, T019, T020 |
| SC-001b | T020 |
| SC-003 | research's next §9 rerun |

Metrics: 10 FR + 5 SC, 22 tasks, coverage 100%, 0 critical/high/medium, 1 low (fixed). Next action: implement T016-T022.
