# Tasks: Applying a plan keeps the song's rights and AI mark (MG-4351)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [quickstart.md](quickstart.md)

## Phase 1: Setup

- [ ] T001 Write the red test in `tests/core_standalone/plan_keeps_rights_check.cpp` (start from `licence_declaration_check.cpp`): a song with two declarations, `ws::compilePlan`, both still there. It fails on today's code; keep the output for the report.

## Phase 2: Foundational

- [ ] T002 Add `keepSongRights` in `include/midigenesis/core/reference_licence.h` and `src/core/reference_licence.cpp`, with the three entry names.

## Phase 3: User Story 1 - The declarations stay (P1)

**Goal**: no way of applying a plan drops a declaration. **Independent test**: `backlog.mg_4351.ac01_*`.

- [ ] T003 [US1] Call it in `ws::attachPlan` (`src/workspace/envelope.cpp`) and beside `keepImportOrigin` in `src/mgl/compiler.cpp`. T001 turns green.
- [ ] T004 [US1] Call it in `orch::wb::loadPlan` (`src/orchestration/workbench.cpp`), `compileOverSong` (`src/orchestration/session_locks.cpp`), `src/orchestration/state.cpp` and `src/orchestration/specialists/specialist_util.cpp`.
- [ ] T005 [US1] Call it where the agents' run makes a proposed version: `src/orchestration/autonomy/autonomy_loop.cpp` and `src/cli/studio/studio_auto.cpp`.
- [ ] T006 [US1] Extend `tests/core_standalone/plan_keeps_rights_check.cpp` by the table of ways, each with and without a locked track, and by the attach step alone.
- [ ] T007 [P] [US1] Slots in `tests/gui/test_mgl_workspace.cpp` (Apply) and `tests/gui/test_composer_workbench.cpp` (Load MGL plan with and without a folder); a CLI test for `studio plan apply` in `tests/cli/`.

## Phase 4: User Story 2 - The copyright line and the AI mark stay (P1)

**Goal**: an imported file's statements about itself stay. **Independent test**: `backlog.mg_4351.ac02_*`, `ac03_export`.

- [ ] T008 [US2] In `tests/core_standalone/plan_keeps_rights_check.cpp`: import a MIDI file with both entries, every way, one plan with another tempo; the package before and after.
- [ ] T009 [P] [US2] In `tests/gui/test_ai_song_flow.cpp`: the request at the stand-in holds no text of the entries, and the send-rights question is as before.

## Phase 5: Polish

- [ ] T010 Register the `backlog.mg_4351.*` tests in `tests/workspace/CMakeLists.txt`, `tests/qt/CMakeLists.txt` and `tests/cli/CMakeLists.txt`.
- [ ] T011 One sentence in `docs/guides/professional.md` where applying a plan is described (FR-006).
- [ ] T012 Set each planted fault of `quickstart.md`, see exactly the named test fail, take it back.
- [ ] T013 Run the targeted tests of `quickstart.md` and the pinned hash tests; none may change (SC-003).

## Dependencies

T001, T002, then T003 to T006; T007 to T009 after T004; T010 to T013 last. MG-4320 and MG-4332 aren't needed. If MG-4332 is on main, T008 also reads the line in the exported MIDI file.

## Parallel

T007 and T009 are in different files.

## Implementation strategy

T001 to T004 already close the four ways of the ledger row. T005 and the rest follow in the same branch.
