# Tasks: MG-4135 The genre field of a brief accepts every style the program lists

**Input**: Design documents from `specs/4135-mg-4135-brief-genre-field-all-styles/`
**Tests**: requested (SC-001..SC-005); each check has a planted fault that it must reject.

## Phase 1: Setup

- [X] T001 Register `composer.brief_genre_accepted`, `composer.brief_genre_unknown`, `composer.brief_genre_one_list` and `composer.brief_genre_planted` (modes of brief_genre_check) in tests/core/CMakeLists.txt and tests/governance/gate_core_step/core-step-dropped-tests.tsv, and `cli.brief_genre` plus `cli.brief_genre_planted` in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `genreProfileIds()` ("the ids of the genre profiles in their order (59; the ten historical presets first)") in include/midigenesis/generators/genre_profiles.h and src/generators/genre_profiles.cpp

## Phase 3: User Story 1 - A listed style works in a brief (P1)

**Independent test**: every listed id is accepted from a file, the command line and the studio.

- [X] T003 [US1] Make `knownGenre` read `genreProfileIds()` in src/composer/brief.cpp
- [X] T004 [US1] Make `--preset` set the brief's genre for every id of `genreProfileIds()` in src/cli/brief_options.cpp
- [X] T005 (gate 22 on b40115a3d4, C:/GIT/MidiGenesis/.claude/worktrees/gate/.autonomy/evidence/MG-1807/20261230T111809Z/test-product.log, sha256 67e8e96f51: test_brief_panel no. 1775 Passed; its case genreList) [US1] Fill the studio's brief genre list from the genre profiles (name shown, id stored, after "Not set") in src/gui/brief_panel.cpp, and add the case to tests/gui/test_brief_panel.cpp
- [X] T006 [US1] Write the accepted check (59 ids in three letter cases, request uses the style) with the planted list of ten in tests/core_standalone/brief_genre_check.cpp
- [X] T007 [US1] Write the person's-way script (a "rock" brief file through `midigenesis_ws compose`, `midigenesis generate --preset rock --mood calm` with the brief's genre in its project; planted list of ten) in tests/cli/brief_genre.cmake

## Phase 4: User Story 2 - An unknown style is named with the list (P1)

- [X] T008 [US2] Add the accepted ids to the genre issue ("'<genre>' is not a known genre profile; known: <id>, ...") in src/composer/brief.cpp
- [X] T009 [US2] Write the unknown check (one issue naming the style and every id; planted refusal without the list) in tests/core_standalone/brief_genre_check.cpp

## Phase 5: User Story 3 - One list (P1)

- [X] T010 [US3] Make the song flow's "available" read `genreProfileIds()` in src/cli/studio/studio_song.cpp
- [X] T011 [US3] Write the one-list check (brief check, command line, available list; planted second list missing one style) in tests/core_standalone/brief_genre_check.cpp

## Phase 6: Polish

- [X] T012 Say in docs/cli/README.md that a brief's genre takes every listed style
- [X] T013 (gate 30 on 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log (run 20261230T205951Z), sha256 cd67b8a57e: core.composer_brief no. 5998 Passed with the four stored briefs, and so did quickstart.md's composer.*, cli.brief_genre* and test_brief_panel) Build the named targets after the gate and run quickstart.md's tests; 0 recorded brief hashes change Quickstart's tests passed in gate 22 (composer.*, cli.brief_genre*, test_brief_panel); no test there says that no recorded brief hash changed, so the box stayed open then. Later the same day: core.composer_brief now reads four stored briefs (ambient, rock, "Jazz", no genre) and compares their bytes and their hash with values computed outside the program. The rest passed again in gate 29 (run 20261230T185651Z at 25f1369be9).

## Dependencies

T001 and T002 first; US1, US2 and US3 share src/composer/brief.cpp and the check file, so they run in order. No parallel tasks.

## Implementation strategy

First delivery: US1 (the refused styles). Then the refusal text, then the one list.

## Phase 7: Convergence

- [x] T014 (a list; independent reader: yes, all six rows are there, C:/GIT/MidiGenesis-tmp/closeout/reads-g34.md, sha256 dcea685408, read at fa8b25def2; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Add the rows of composer.brief_genre_*, cli.brief_genre and cli.brief_genre_planted to tests/test-audit.tsv (test_audit.cmake -DBLESS=ON after the build) per plan: Testing (partial) The six rows are in tests/test-audit.tsv; a reader can confirm it.
- [X] T015 (same log, all Passed: composer.brief_genre_accepted, _unknown, _one_list, _planted no. 275 to 278, cli.brief_genre no. 4055 "brief_genre: OK", cli.brief_genre_planted no. 4056 "brief_genre: N failure", as its pass rule asks, test_brief_panel no. 1775 with the planted list of ten; a gate run took the place of the try build) Run the targeted tests and the planted runs from the batch Q try build and record their summary lines per SC-001..SC-005 (partial)
