# Tasks: a v4 gate that cannot measure refuses the edit

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/check-refusal.md
**Tests**: requested (SC-001: analysis.gate_not_measured_refuses).

## Phase 1: Setup

- [X] T001 [P] Register CTest `analysis.gate_not_measured_refuses` (mg_core_tests `v4_target_check not_measured`, PASS_REGULAR_EXPRESSION "v4_target_check not_measured: OK") in tests/analysis/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Give `gateJson` a refuse-unmeasured switch in src/analysis/v4_target.cpp: a row with status not_measured becomes status "fail", detail "<reason>_not_measured", and "<reason>_not_measured" is added to failed; `songJson` passes it through; only `checkTarget`'s v4 call sets it

## Phase 3: User Story 1 - hook_not_measured (P1)

- [X] T003 [US1] In parentRows (src/analysis/v4_target.cpp) the no-definition hook row becomes status not_measured (so the switch names it hook_not_measured)
- [X] T004 [US1] Update MG-3718 expectations: tests/analysis/v4_target_check.cpp (hook case), tests/cli/fault_check.cmake and tests/cli/occurrences_join_position.cmake read `hook_not_measured`

## Phase 4: User Story 2 - every unmeasured gate refuses (P1)

- [X] T005 [US2] Case `not_measured` in tests/analysis/v4_target_check.cpp: no hook (hook_not_measured), rules without range, parse, gate terms or the four fault_rise families (each its reason), an unknown gate-term value, and a fully measured check with no `_not_measured` reason; code stays chart.gate.<reason>

## Phase 5: User Story 3 - score, v1 and editGates unchanged (P1)

- [X] T006 [US3] In the `not_measured` case: v1 rows keep not_measured; `scoreTarget` keeps not_measured rows; `editGates` keeps not_measured rows
- [ ] T007 [US3] v1 165 `target score` before/after identical, in the combined §9 rerun record (MidiGenesis-tmp/chart2/s9-remedy-<sha>.md)

## Phase 6: Polish

- [X] T008 [P] Help text in src/cli/target_cli.cpp and one sentence in docs/cli/README.md: an unmeasured gate refuses with `<gate>_not_measured`
- [ ] T009 Build mg_core_tests and midigenesis through the build token; run analysis.gate_not_measured_refuses, analysis.fault_hook_measured, cli.fault_check, cli.occurrences_join_position, cli.target_*

## Dependencies

T002 → T003 → T004, T005, T006; T008 any time; T009 last but T007 (after the rerun).

## Implementation strategy

US1 first (the field case), then the general switch tests, then the unchanged readers.
