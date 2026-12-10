# Analysis report: MG-1045 (spec, plan, tasks)

Run 2026-12-09 after /speckit-tasks; constitution `.specify/memory/constitution.md` loaded.

| ID | Category | Severity | Location | Summary | Disposition |
|---|---|---|---|---|---|
| C1 | Coverage | MEDIUM | spec FR-010 (optional renders); tasks | Optional operator renders had no task | Fixed: T017 copies them under the neutral labels |
| A1 | Ambiguity | LOW | spec FR-002 vs REV-14 draft text | Formulas derived from the hand table; the draft wording not yet compared | Accepted: T021 compares at implement time; differences go to research (open question) |
| D1 | Dependency | LOW | tasks start condition; Assumptions | Needs MG-1044 (records) and MG-1043 (order generator); MG-1047 extends stats | Accepted: pipelined rule; existing `mcnemarExact`/`signTest` used now |
| I1 | Inconsistency | LOW | plan names `tools/evidence/kit/verify` and `packet` | Matches the plan entry's file list | No change needed |

Coverage: FR-001..FR-012 (12) each map to tasks (FR-001 T003, T007; FR-002 T006; FR-003 T007; FR-004 T004, T020;
FR-005 T009; FR-006 T012; FR-007 T014; FR-008 T017; FR-009 T017, T018; FR-010 T017; FR-011 T001-T019; FR-012 T005,
T011, T016). SC-001..SC-005 map to T008, T010, T013, T015, T019. Coverage 100%. Unmapped tasks: none. Ambiguity 1,
duplication 0, critical 0. Constitution: no conflict.

Next: implement after MG-1044 (pipelined; not in this run).

## Re-analysis 2026-12-10 (research positions a6)

| ID | Severity | Finding | Disposition |
|----|----------|---------|-------------|
| F1 | MEDIUM | data-model listed `program_changed`, lacked `reimport_equal`, `scope_checks_failed`, `track_id_ambiguous`, `locked_program_changed` | Fixed in data-model.md |
| F2 | MEDIUM | US4 named a locked program change only as a values-unchanged fault | Fixed: US4 states the track leaves O |
| F3 | LOW | plan "round trip" wording for the re-import check | Fixed in the structure line; the T021 history notes stay as written |
| C1 | LOW | T023 done but unticked | Ticked at implement |
| U1 | LOW | ambiguous base not stated | Edge case added: the base is the reference, never invalid; flag recorded |

Coverage 100% (FR-001/002/003/007 -> T024-T026; SC-004/SC-006 -> T026/T027); no constitution conflict; 0 critical.
