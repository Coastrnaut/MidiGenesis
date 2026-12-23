# Tasks: MG-4149 The person's list of artist and song names is used for every AI plan

**Input**: the documents in this folder. **Tests**: asked for (AC-1 to AC-4, SC-005), each with a planted fault.

A box is ticked only after the code was compiled and its test passed. Names in tests are invented ("Zorblax Quintet", "Quib Ferro", "Vel").

## Phase 1: Setup

- [ ] T001 [P] Register `ai.name_list` (new file tests/mgl/name_list_check.cpp) in tests/mgl/CMakeLists.txt and `cli.studio_song_name_list` (new file tests/cli/studio/song/name_list_check.cpp) in tests/cli/CMakeLists.txt; set `MIDIGENESIS_NAME_LIST=none` for every test in tests/CMakeLists.txt

## Phase 2: Foundation (blocks every story)

- [ ] T002 Write tests/mgl/name_list_check.cpp for the reader: the order of the three places; "at most 256 KiB" (exactly 256 KiB is read, one byte more is an error); a mark at the start; remarks; names of one character; 0 names; no file; and each error case (folder, too large, zero bytes, invalid UTF-8, a named file that is missing) and the value `none`, with the path and the cause in the message
- [ ] T003 Make the settings folder a function of its own in include/midigenesis/workspace/consent_store.h and src/workspace/consent_store.cpp, with the same result for the consent store
- [ ] T004 Write the reader in include/midigenesis/workspace/name_list.h and src/workspace/name_list.cpp (error `ws.name_list.unreadable`)

## Phase 3: User Story 1 - A plan with a listed name is refused (P1)

**Goal**: the list reaches the check in the window and in `studio song create`. **Independent test**: a scripted AI answers with a listed name in the title.

- [ ] T005 [P] [US1] Add to tests/mgl/plan_artist_scan_check.cpp: a short name inside a longer word with an accent isn't found; the same name between curly quotation marks, next to a long dash and next to a no-break space is found (FR-008)
- [ ] T006 [P] [US1] Write tests/cli/studio/song/name_list_check.cpp: a listed name in the title is refused twice (2 calls, `plan.artist_reference`, `names_checked`, no accepted plan); a clean second answer is accepted; without a file the same plan is accepted and `names_checked` is absent (AC-1). Planted: the list isn't handed over
- [ ] T007 [P] [US1] Add a case to tests/gui/test_refused_plan_view.cpp: the same refusal in the window, no plan to approve, and the number of names in the status (AC-1, FR-007). Planted: the list isn't handed over
- [ ] T008 [P] [US1] Add a case to tests/mgl/long_plan_outline_check.cpp: a plan made in several steps is refused with the list and accepted without it (FR-010)
- [ ] T009 [US1] Decode the character next to a match in src/orchestration/plan_artist_scan.cpp
- [ ] T010 [US1] Read the list and hand it to the planner before the request in src/cli/studio/studio_song.cpp; `names_checked` in the result, in the error result and in the output schema
- [ ] T011 [US1] Read the list and hand it to the planner before the request in src/gui/ai_song_flow.h and src/gui/ai_song_flow.cpp; the settings file comes from src/gui/studio_shell.cpp
- [ ] T012 [US1] Hand the list to the check in include/midigenesis/orchestration/long_plan.h and src/orchestration/long_plan.cpp

## Phase 4: User Story 2 - The repair field gives the same reason (P1)

**Goal**: the repair field and the planner check with the same options. **Independent test**: check the refused text again, then without the name.

- [ ] T013 [US2] Extend the case in tests/gui/test_refused_plan_view.cpp: the unchanged text shows `plan.artist_reference` with its line and stays refused; the text without the name is accepted (AC-2). Planted: the repair checks without the list
- [ ] T014 [US2] Make the options of a local repair check in one function in include/midigenesis/orchestration/llm_song_plan.h and src/orchestration/llm_song_plan.cpp; use it in both repairs of the planner
- [ ] T015 [US2] Read the list again in `checkRepair` and `saveRepair` in src/gui/ai_song_flow.cpp

## Phase 5: User Story 3 - A list that cannot be read (P1)

**Goal**: nothing is asked and the cause is told. **Independent test**: a file with zero bytes at the place of the list.

- [ ] T016 [US3] Extend tests/cli/studio/song/name_list_check.cpp: exit 5, `studio.validation.name_list`, the path, 0 calls, no recorded request; the same with `--dry-run` and with `--fallback offline`; without a provider the plan is made (AC-3). Planted: the list counts as empty
- [ ] T017 [US3] Extend tests/gui/test_refused_plan_view.cpp: 0 calls, the step unchanged, the path in the status; a repair isn't saved (AC-3). Planted: the list counts as empty
- [ ] T018 [US3] Stop before the request in src/cli/studio/studio_song.cpp and src/gui/ai_song_flow.cpp

## Phase 6: User Story 4 - The list stays private (P1)

**Goal**: no other name leaves the file. **Independent test**: search everything that was written.

- [ ] T019 [US4] Extend tests/cli/studio/song/name_list_check.cpp: after a refusal and a finished song, the two other names are in no file of the project folder, no exported file, no output of the command and no text of the request (AC-4). Planted: a reason that quotes the list; and the search itself finds a name that was put there

## Phase 7: Last steps

- [ ] T020 [P] Describe the file, its places, its errors and `names_checked` in docs/cli/README.md and docs/guides/ai-composer.md
- [ ] T021 Build; run the tests of quickstart.md and `^governance\.(interface_index|r6_test_honesty)$`; add the rows of the new tests to tests/test-audit.tsv and tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T022 Try each planted fault of T006, T007, T013, T016, T017 and T019 and write down which check caught it

## Dependencies

T001 to T004 come first. US1 comes next. US2 and US3 use the reading place of US1; US4 uses the refusal of US1. T021 and T022 need a build.

**In parallel**: T005, T006, T007 and T008 are in four different files.

**First useful state**: Phases 1 to 3 (a listed name is refused). US3 belongs to the same delivery, because an unreadable list would otherwise give false safety.

## Phase 8: Convergence and reader OO

- [ ] T023 Search the window's own folder (song, journal, records of the calls) for the other names of the list in tests/gui/test_refused_plan_view.cpp, with a control that finds the refused name, per SC-003 (partial)
- [ ] T024 A listed name with a no-break space, an underline or another apostrophe is found, and the built-in phrases stay as they were, src/orchestration/plan_artist_scan.cpp and tests/mgl/plan_artist_scan_check.cpp, per FR-012; planted: C:/GIT/MidiGenesis-tmp/spec-handover/planted-4149-name-only-as-written.patch
