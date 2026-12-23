# Tasks: MG-4136 The offline way from a brief to a plan follows a length given in the text

**Input**: Design documents from `specs/4136-mg-4136-offline-plan-follows-length/`
**Tests**: requested (SC-001..SC-005); each check has a planted fault that it must reject.

## Phase 1: Setup

- [ ] T001 Register `composer.plan_length_stated`, `composer.plan_length_default`, `composer.plan_length_replay` and `composer.plan_length_planted` (modes of plan_length_check) in tests/core/CMakeLists.txt and tests/governance/gate_core_step/core-step-dropped-tests.tsv, and `cli.plan_length` plus `cli.plan_length_planted` in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Add `StatedLength lengthFromText(text, reading)` (`seconds` 1..3600 or `bars` 1..2048, the first in the text, with the phrase; empty before reading 3; the "N bars" word rule of the spec's Clarifications) in include/midigenesis/composer/brief.h and src/composer/brief.cpp
- [ ] T003 Add `PlanDefaults.statedBars` ("the bars a brief's text states, 0 when none; not stored, not compared") in include/midigenesis/orchestration/plan_editing.h

## Phase 3: User Story 1 - A length in the text is the plan's length (P1)

- [ ] T004 [US1] Fill `targetSeconds` from a stated length in seconds or minutes when the brief has no duration field, in toPlanBrief in src/composer/brief.cpp
- [ ] T005 [US1] Scale the draft's sections to a stated length in bars (proportions kept, the last takes the rest) and set `defaults.statedBars` (`defaults.sections` keeps the value it had before the scaling), in planDraftFromBrief in src/composer/brief.cpp
- [ ] T006 [US1] Add the "length" row in bars (kept within one bar per plan section) to planTranslation in src/orchestration/plan_report.cpp, and clear `statedBars` where the studio's given sections replace them in src/cli/studio/studio_song.cpp
- [ ] T007 [US1] Write the stated check (90 seconds, 3 minutes, 32 bars through planDraftFromBrief and SongSessionPlanner-free offline planning: lead composer on the draft's length; the row texts; the bar phrases that are no song length) in tests/core_standalone/plan_length_check.cpp
- [ ] T008 [US1] Write the person's-way script (`midigenesis_ws studio song create --brief FILE --until plan --json`, the translation's length row for the three briefs; planted fixed 20 bars) in tests/cli/plan_length.cmake

## Phase 4: User Story 2 - Without a length the plan is as today (P1)

- [ ] T009 [US2] Write the default check (no length, a field that wins, out-of-range lengths: today's draft, every section row "default") in tests/core_standalone/plan_length_check.cpp

## Phase 5: User Story 3 - Stored briefs replay unchanged (P1)

- [ ] T010 [US3] Mark a brief whose text states a length with reading 3 in markNewBrief, and add `its plan keeps the default length, not "<phrase>"` to readingNote, in src/composer/brief.cpp
- [ ] T011 [US3] Write the replay check (unmarked and 2-marked briefs with "90 seconds" give today's draft field by field; the unmarked one's note) in tests/core_standalone/plan_length_check.cpp

## Phase 6: Polish

- [ ] T012 Say in docs/cli/README.md that the offline plan takes a length from the text of a new brief
- [ ] T013 Build the named targets after the gate and run quickstart.md's tests

## Dependencies

T002 and T003 first; the stories share src/composer/brief.cpp and the check file, so they run in order.

## Implementation strategy

First delivery: US1. Then the default check, then replay.

## Phase 7: Convergence

- [ ] T014 Add the rows of composer.plan_length_*, cli.plan_length and cli.plan_length_planted to tests/test-audit.tsv (test_audit.cmake -DBLESS=ON after the build) per plan: Testing (partial)
- [ ] T015 Run the targeted tests and the planted runs from the batch Q try build and record their summary lines per SC-001..SC-005 (partial)

## Phase: the reader's findings of 22 December

- [ ] T016 [US1] Write the red rows first: 20 typed texts (with "a 12-bar blues, 3 minutes", "change the chord every 4 bars", "drums enter after 8 bars") and the note in tests/core_standalone/plan_length_check.cpp, the note on the person's way in tests/cli/plan_length.cmake
- [ ] T017 [US1] Read bars as the song's length only in the forms of the Clarifications (barsPhrases, statedBars in src/composer/brief.cpp)
- [ ] T018 [US2] Add lengthNote (include/midigenesis/composer/brief.h, src/composer/brief.cpp) and show it with the stored brief's note on `studio song create --brief` (src/cli/studio/studio_song.cpp) and as `length_note` of `midigenesis_ws compose` (src/cli_ws/ws_cli.cpp)
- [ ] T019 Build once with every fix of the branch and run composer.plan_length_* and cli.plan_length(_planted)
- [ ] T020 [US3] Write the red checks first: a brief saved with its length field set is marked, and the cleared field gives the text's length (fieldMark in tests/core_standalone/plan_length_check.cpp, planted "the earlier mark rule"; lengthFieldMark in tests/gui/test_brief_panel.cpp)
- [ ] T021 [US3] Mark the brief also while the length field is set (markNewBrief in src/composer/brief.cpp)
- [ ] T022 [US1] Write the red rows first: every text of the second reader, the earlier tables and at least ten made-up texts (half with parts) in the length table of tests/core_standalone/plan_length_check.cpp; the note naming each length's owner; parts and a song with a part on the person's way (tests/cli/plan_length.cmake); the note in the studio window (textNotesShown in tests/gui/test_brief_panel.cpp)
- [ ] T023 [US1] Read every length and time first, then decide each one's owner from its clause (lengthMentions, lengthFromText, lengthNote in src/composer/brief.cpp); show the length note in the brief panel (src/gui/brief_panel.cpp)
