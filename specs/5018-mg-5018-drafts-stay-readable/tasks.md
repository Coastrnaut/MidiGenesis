# Tasks: Drafts that are stored can be read again (MG-5018)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/draft-limit.md](contracts/draft-limit.md), [quickstart.md](quickstart.md)

**Tests**: asked for in the feature description; written first.

## Phase 1: Setup

No setup: the test programs exist and take new files by themselves.

## Phase 2: Foundational

- [ ] T001 Give the draft bundle the length of its stored form, counted with the writer that stores it, in include/midigenesis/workspace/plan_bridge.h and src/workspace/plan_bridge.cpp

## Phase 3: User Story 1 - What the song takes, it gives back (P1)

**Goal**: a draft that would make the stored form longer than 4 MiB is refused before the write.

**Independent Test**: fill a branch with line breaks, quotes and non-English letters, open it again, compare.

- [ ] T002 [P] [US1] Show the fault: fill a branch with each kind of character as far as it goes, read it back after every save, and compare the measured with the stored length, in tests/core_standalone/workspace_plan_bridge_check.cpp
- [ ] T003 [P] [US1] Show the fault in the window: a text that fits comes back, one that doesn't is refused, stays in the window and is named there as not stored (its file at the close comes with MG-4942), in tests/gui/test_mg5018_drafts_stay_readable.cpp
- [ ] T004 [US1] Refuse a change when the stored form would be longer than 4 MiB and would get longer, with the sentence of contracts/draft-limit.md, in src/workspace/plan_bridge.cpp
- [ ] T012 [US1] Say in the plan panel that the typed text was not stored and why, in src/gui/mgl_editor.cpp (taken over from MG-4942 when this feature went onto main without it)

- [ ] T011 [US1] Say the reason and the way out when the record of an AI run is refused, in src/gui/composer_session.cpp, with a test in tests/gui/test_composer_save_status.cpp

## Phase 4: User Story 2 - Drafts from before are readable (P1)

**Goal**: 4 MiB of text in any characters, as an earlier version stored them, are shown again.

**Independent Test**: store such a bundle without the check; open the song; compare.

- [ ] T005 [P] [US2] Store 4 MiB of letters, of line breaks and of control characters as an earlier version did, read them back, and change them to longer and shorter texts, in tests/core_standalone/workspace_plan_bridge_check.cpp
- [ ] T006 [P] [US2] Open, close and open again a song with such drafts in the window, then type a longer and a shorter plan text, in tests/gui/test_mg5018_drafts_stay_readable.cpp
- [ ] T007 [US2] Read bundles of at most 25 MiB, with the limit of 1 MiB for one draft as before, in src/workspace/plan_bridge.cpp

## Phase 5: Polish

- [ ] T008 Name the limit in docs/guides/professional.md
- [ ] T009 Plant five faults and record the red results: the texts added up instead of the stored form; older bundles unreadable; a shorter text refused above the limit; the commas between the drafts not counted; only the code said for a refused run record
- [ ] T010 Run the tests of quickstart.md and `ctest --preset agent-ninja-product`; record the logs

## Dependencies

T001 → T004, T007. T002 and T003 are red before T004; T005 and T006 are red before T007. T009 and T010 need a build.

## Parallel example

T002 and T003 change different files, and so do T005 and T006.

## Implementation strategy

Story 1 alone stops new losses. Story 2 brings back what was already lost to the reader. Both go in together.
