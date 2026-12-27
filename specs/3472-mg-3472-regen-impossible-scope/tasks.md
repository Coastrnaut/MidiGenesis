# Tasks: A regeneration that cannot be done is refused (MG-3472)

**Input**: spec.md, plan.md, research.md, contracts or data model beside this file. Brought up to date with `/speckit-tasks` on 2026-12-13; numbers from before stay, new tasks have higher ones.

Setup and shared ground: nothing to do, the feature uses what exists.

## Phase 1: User Story 1 - Be told that it can't be done (P1, first useful step)

**Independent test**: regenerate the bass of a locked section

- [x] T001 [US1] Write `tests/core_standalone/regen_impossible_scope_check.cpp` (SC-001 to SC-003)
- [x] T002 [US1] Refuse covered scopes in `src/generators/edit.cpp` (FR-001)
- [x] T006 [US1] The refusal says how to regenerate the other tracks: `src/generators/edit.cpp`; the list of variants shows it: `src/orchestration/variants/variant_jobs.cpp`, `src/gui/variant_generation_panel.cpp` (FR-005)
- [x] T007 [US1] Case in `tests/core_standalone/variant_jobs_check.cpp`: a failed offline variant keeps the reason, an older record without it is read

## Phase 2: User Story 2 - A report that is true (P1)

**Independent test**: compare report and song; plant wrong numbers

- [x] T003 [US2] Entries for each track, text lines from them, comparison before the result is handed over: `src/generators/edit.cpp` (FR-002 to FR-005)
- [x] T008 [US2] Texts count bars from 1 and name notes left out because of locks: `src/generators/edit.cpp`, `tests/core_standalone/regen_impossible_scope_check.cpp` (FR-002)

## Phase 3: Finish

- [x] T004 Register the test and its audit row in `tests/test-audit.tsv`; compile
- [X] T005 Run the tests. Run deferred to the final test run. (met: core.regen_impossible_scope, core.regen_scope_standalone and core.variant_jobs passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Order

T001 before T002 and T003; T002 before T006; T003 before T008. A test is written before the code that it checks. The first phase alone is of use to a person.

## Phase 4: Convergence

- [x] T009 Say in the refusal of a track with a lock of its own, too, that the others can be regenerated without it: `src/generators/edit.cpp`, case in `tests/core_standalone/regen_impossible_scope_check.cpp` per US1/AC3 (partial)
