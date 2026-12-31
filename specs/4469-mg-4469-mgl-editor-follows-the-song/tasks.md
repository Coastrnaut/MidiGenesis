# Tasks: The MGL editor shows the plan text of the song and branch in the window (MG-4469)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/words.md](contracts/words.md), [quickstart.md](quickstart.md)

**2026-12-31**: read with spec.md, "What is on main already". T002, T003 and T005 are done by one step `showStored` that the window calls; T008 has the
one case "no song" (the other two are rules of main with tests of their own). No box is ticked.

## Phase 1: Setup

- [ ] T001 Write the red test `ac01` in `tests/gui/test_mgl_follows_branch.cpp` (new): the studio window, a song folder with `main` and "slow" and a plan text on each, change the branch by `switchBranchInteractive`, type one letter in the editor, change back; read both stored texts. It fails on today's code; keep the output for the report.

## Phase 2: Foundational

- [ ] T002 The place, `fill` and `followSong` in `src/gui/mgl_editor.h` and `src/gui/mgl_editor.cpp`; the step of typing stores nothing while a text is filled in; the editor fills itself when it is made on an attached song.

## Phase 3: User Story 1 - Each branch keeps its own plan text (P1)

**Goal**: nothing typed on one branch replaces the text of another. **Independent test**: `backlog.mg_4469.ac01` to `ac05`, `ac07`.

- [ ] T003 [US1] Fill at a change of place, empty without a stored text, in `src/gui/mgl_editor.cpp`. T001 turns green.
- [ ] T004 [US1] The leftovers of the text before go (problems, marks, dry run, first press on Apply, completion list, Apply off, status) in `src/gui/mgl_editor.cpp`.
- [ ] T005 [US1] Take the two lines that fill the editor after opening out of `afterSongAttached` in `src/gui/mainwindow.cpp`; the restored text after opening is still shown by every door.
- [ ] T006 [US1] Tests `ac02`, `ac03`, `ac04`, `ac05` and `ac07` in `tests/gui/test_mgl_follows_branch.cpp`.

## Phase 4: User Story 2 - Text that no song could take (P2)

**Goal**: such a text is offered, never lost or mixed in. **Independent test**: `backlog.mg_4469.ac06`.

- [ ] T007 [US2] Remember whether the song took the text, put it aside at a change of place, line and button of [contracts/words.md](contracts/words.md) in `src/gui/mgl_editor.h` and `src/gui/mgl_editor.cpp`.
- [ ] T008 [US2] Test `ac06` (no song) in `tests/gui/test_mgl_follows_branch.cpp`.

## Phase 5: Polish

- [ ] T009 [P] `docs/guides/professional.md`, "Switch branches" and the list in "Versions and branches": each branch keeps its own unfinished plan text, and what is offered when a text belongs to no song.
- [ ] T010 Register the `backlog.mg_4469.*` tests in `tests/qt/CMakeLists.txt`.
- [ ] T011 Go through the existing tests named in [research.md](research.md); change only their order of steps where the new rule asks for it.
- [ ] T012 Set each planted fault of `quickstart.md`, see exactly the named test fail, take it back.
- [ ] T013 Run the targeted tests of `quickstart.md`.

## Dependencies

T001, T002, then T003 to T006, then T007 and T008; T009 to T013 last. MG-4467 isn't needed in the code.

## Parallel

T009 beside everything after T003.

## Implementation strategy

Phase 3 alone ends the loss of a stored text. Phase 4 belongs to the same branch: without it, phase 3 would drop text typed before a song is open.
