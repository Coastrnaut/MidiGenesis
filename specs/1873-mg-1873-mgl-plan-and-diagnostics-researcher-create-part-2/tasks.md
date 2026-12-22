# Tasks: Base plan feasibility check before sealing (MG-1873)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/base-check.md

## Phase 1: Setup

- [X] T001 Add RESUME.md to specs/1873-mg-1873-mgl-plan-and-diagnostics-researcher-create-part-2/ (removed in the last commit)

## Phase 2: User Story 1 - infeasible bases caught before sealing (P1)

**Independent test**: `ctest -R "^evidence\.kit_base_check$"`

- [X] T002 [US1] Write tests/evidence/kit/base_check.cmake: a feasible synthetic base (16+ locked notes, 8+ scope notes, notes in every scope bar) gives `feasible: true, codes: []`; one planted brief per code (compile_failed alone, scope_bar_empty, scope_notes_below_minimum, locked_notes_below_minimum, lock_check_vacuous with no lock track, scope_check_vacuous with scope = whole song and all tracks); refusals evidence.kit.base_plan_missing and evidence.kit.scope_invalid (exit 7); the same brief with seeds 7 and 99 gives byte-identical output; no output contains a pitch name or plan text; pass line "kit_base_check: OK"
- [X] T003 [US1] Implement tools/evidence/kit/ops/scoped/base_check.cpp: `kit base-check --brief FILE`, schema "mg.kit.base_check/1", seed 0 always (`orch::wb::loadPlan(plan, 0)`), scope bars from_bar..to_bar inclusive counted from 1, note placed by its start tick, minimums 8 and 16, planted pitch edit (+1, or -1 at 127) on a copy for the lock and out-of-scope comparisons; codes in contract order
- [X] T004 [US1] Declare `Command baseCheckCommand()` in tools/evidence/kit/ops/scoped/scoped.h, register it in tools/evidence/kit/kit_commands.cpp, add the source to tools/evidence/CMakeLists.txt
- [X] T005 [US1] Register evidence.kit_base_check in tests/evidence/CMakeLists.txt (LABELS evidence, TIMEOUT 600, PASS_REGULAR_EXPRESSION "kit_base_check: OK"); add the honesty entry in tests/r6/end_user_paths/honesty-reasons.json if the check requires it

## Phase 3: Polish

- [X] T006 Regenerate the interface index for the new CLI command (docs interface index target), build mg_evidence, run the test plus `^governance\.(interface_index|r6_test_honesty)$`, write evidence/run.md in the spec folder and delete RESUME.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 (single story, sequential: shared files).

## Implementation strategy

One story; MVP is the whole feature.
