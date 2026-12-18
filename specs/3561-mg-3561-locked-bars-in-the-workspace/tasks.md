# Tasks: MG-3561 locked bars in the song workspace

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md

Tests are written and compiled, not run: the one full run comes later. `[P]`: other files, can go beside the task before.

## Phase 1: Setup

- [x] T001 Register `tests/core_standalone/locked_bars_workspace_check.cpp` and `tests/core_standalone/section_place_check.cpp`, and the source `src/core/section_place.cpp`, in the CMake lists

## Phase 2: Foundational

- [x] T002 `checkHeardAsBefore`, `heardOtherwiseKeys` and `trackHeardOtherwise` in `include/midigenesis/orchestration/lock_check.h` and `src/orchestration/lock_check.cpp`; `checkLocksBeforeSaving` uses the same inner functions (FR-004, FR-005)
- [x] T003 [P] `sectionPlace` and `findSection` in `include/midigenesis/core/section_place.h` and `src/core/section_place.cpp` (FR-007)
- [x] T004 `sectionLockChanges` and the exemption by place in `include/midigenesis/orchestration/state.h` and `src/orchestration/state.cpp` (FR-008)

## Phase 3: User Story 1 - New changes keep locked bars as they are heard (P1)

**Goal**: every new change is refused or, in a merge, its item kept out. **Independent test**: a key change before a locked Chorus.

- [x] T005 (written, not run; run deferred to the final test run) [US1] Cases in `locked_bars_workspace_check.cpp`: person, compiled plan, role draft, approval, constraints, resolved merge; key, tempo, metre, controller; before, in and after the bars; old value given back; nothing left behind (FR-001, FR-002, SC-001)
- [x] T006 [US1] The service asks for every change except going back, in `src/workspace/service.cpp` (FR-001, FR-003)
- [x] T007 [US1] The places ahead of it: `src/workspace/envelope.cpp`, `merge_conflicts.cpp`, `request_journal.cpp`, `workbench_bridge.cpp` (FR-002)
- [x] T008 [US1] Roles: `src/orchestration/state.cpp`, `result_ingestion.cpp`, `song_tools.cpp`, `specialists/specialist_util.cpp` (FR-002)
- [x] T009 [US1] Templates: `src/arrange/templates.cpp`, `template_alternative.cpp` (FR-002)
- [x] T010 [US1] Plain merge, `src/workspace/selective_merge.cpp`: the two calls of plan D8 (the case "ten other changes come over" is T022)

## Phase 4: User Story 2 - Going back and changing one's mind (P1)

**Goal**: undo, redo and restore always work. **Independent test**: a project that already holds such a change.

- [x] T011 (written, not run; run deferred to the final test run) [US2] Cases: undo, redo and restore across a stored key change under a locked section; unlock, change, lock as three versions; unlock and change in one step refused; a stored project with such a change opens and its versions can be read (FR-003, FR-006, SC-002)
- [x] T012 [US2] The content question of a lock change in `src/workspace/service.cpp` (FR-006)

## Phase 5: User Story 3 - Two sections with one name (P2)

**Goal**: the one that is meant. **Independent test**: two sections "Chorus", unlock the second.

- [x] T013 (written, not run; run deferred to the final test run) [US3] Cases in `section_place_check.cpp` (one, several, none, same bar, a real name that looks like a place, more than eight) and in `locked_bars_workspace_check.cpp` (unlock one of two, lock the second, the first stays protected, old list of locks unchanged) (FR-007, FR-008, FR-010)
- [x] T014 [US3] Service and bridge: `src/workspace/service.cpp` (`withLockMarksOf`, exemptions), `src/workspace/document_bridge.cpp` (FR-008)
- [x] T015 (written, not run; run deferred to the final test run) [US3] Lock edit of roles in `src/orchestration/state.cpp`, with a case in `tests/unit/test_orch_state.cpp` (FR-007)
- [x] T016 (written, not run; run deferred to the final test run) [US3] `src/cli/studio/studio_edit.cpp`, with a case in `tests/cli/studio/edit/studio_edit_core_check.cpp` (FR-007)
- [x] T017 (written, not run; run deferred to the final test run) [US3] Guarded section in `src/mcp/tools/evolution_tools.cpp`, with a case in the test of that tool (FR-007)
- [x] T018 (written, not run; run deferred to the final test run) [US3] Plan outline in `src/gui/composer_workbench.cpp`, with a case in the test of that window (FR-009)

## Phase 6: Polish

- [x] T019 [P] One sentence each in `docs/cli/README.md` and the guide of the AI tools (FR-004, FR-007)
- [X] T020 Ten projects without locks, before and after, by hand: same versions and fingerprints (FR-010, SC-003). Done 2026-12-18 with `tests/core_standalone/lockfree_versions_check.cpp` (`core.lockfree_versions`), see "Converge (2026-12-18)".
- [x] T021 A test named for each half of every MUST, as a table in spec.md

## Order

T001, then T002 to T004. Story 1 before story 2, because going back is the exception to its rule. Story 3 needs T003 and T004 only. T010 waits for T002 to be merged. The first useful step is story 1 with story 2: without the exception the rule must not ship.

## State on 2026-12-13 (stopped by the owner's order: finish only, then stop)

Done and compiled before this point: T002, T003, T004 code; the places of D2. Written: T005, T011, T013 cases in `locked_bars_workspace_check.cpp` and `section_place_check.cpp`, cases in `test_orch_state.cpp`, `studio_edit_core_check.cpp`, `test_mcp_evolution.cpp`, `test_composer_workbench.cpp` (written, not run). T010 added after the merge of integ c6ab97a3f.

Open:

- [x] T022 [US1] (written, not run) Merge case in `locked_bars_workspace_check.cpp`: a branch with a new volume at bar 1 on the Lead and ten note changes; the ten come over, the track is a conflict "locked" with "keep current" only (FR-001a, SC-003a)
- [x] T023 Implement and converge (see below). Open: T020 only.

## Convergence (2026-12-14)

Checked against spec.md FR-001..FR-010 and SC-001..SC-004 and plan.md D1..D8: every requirement has code and a written test (table in spec.md). No new tasks.

- Open: T020 (ten projects without locks before and after, by hand). Nobody has tried it.
- Not run: every test of this feature (BUILD-1000 rule 1). Compiled only.
- Limit kept in plan.md D8: a track's name, instrument, volume setting and controllers are one merge item, so keeping the current track keeps them together.
- Finding (not this feature): a merge leaves out the incoming branch's tempo, metre and key without saying so; and MG-3562 (compile --base loses controllers silently).

## Converge (2026-12-18)

- **T020 / SC-003 / FR-010**: `lockfree_versions_check --list` takes ten songs without locks (1-3 pitched tracks, drums in five, two sections called "Chorus" in five, chords) through the same changes as the studio: notes, key, tempo, metre, a controller, two sections of one name, an approval, constraints, a draft branch and its merge, undo, redo and restore, with a fixed clock and fixed ids. It lists every version on both branches with its envelope, score, lock, constraint and plan hashes, parents and token (431 lines, 250 versions). Built from 27e208a51 (the revision before the MG-3561 code, 3cb447cd9^) and from 25c2cb062 plus this test, the two listings are byte-equal (SHA-256 745937345ee641225a177d400f211e5fcf3df3678cc17b1f862f64ff3dd8e4da both); no change was refused. The listings were compared in a scratch folder outside the repository; the test stays in the suite as `core.lockfree_versions` (no change of a song without locks is refused) and can repeat the comparison at any two revisions.
- **Tests that were written, not run**: all run and pass on 25c2cb062: `core.locked_bars_workspace`, `core.section_place`, `core.lockfree_versions`, `test_orch_state`, `core.r6_studio_edit_ops`, `core.r6_studio_locks`, `cli.r6_studio_edit`, `test_mcp_evolution`, `test_composer_workbench`, `test_composer_workbench_core`, with the other lock, merge and workspace tests (161 of 161 passed). They had also passed in gates 4 and 6 (ledger notes).
- Guard rail (lead, 2026-12-18): locks never change existing song bytes or scores. Songs without locks: same versions and fingerprints (above). Songs with locks: a change is refused or stored as asked; nothing is rewritten.
- `ctest --preset agent-ninja-product`: 2394 of 2395 passed; `cli.r6_studio_core_host_parity` failed only because the slot had rebuilt `mg_core_tests` alone after a commit (two binaries with different build provenance); after a full build it passes.
- No unbuilt work remains.
