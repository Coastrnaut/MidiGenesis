# Tasks: MG-3948 Request words are read as whole words

**Input**: Design documents from `specs/3948-mg-3948-request-words-whole-words/`

**Tests**: requested; each acceptance check has a planted fault that it must reject.

## Phase 1: Setup

- [x] T001 Add tests/core_standalone/prompt_words_check.cpp and register `ai.prompt_whole_words`, `ai.prompt_readback_same_words`, `ai.prompt_whole_words_replay` and `ai.prompt_words_planted` in tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv and tests/test-audit.tsv (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)

## Phase 2: Foundational

- [x] T002 Add `RequestReading`, the fourth argument of `compilePrompt` (default: the earlier reading) and `compileNewPrompt` in include/midigenesis/ai/ai.h and src/ai/ai.cpp, with the matching rules of contracts/reading.md (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)

## Phase 3: User Story 1 - A key does not ask for an instrument (P1)

**Independent test**: "jazz in C sharp minor" and "jazz in D minor" have equal parts; the read-back names no stated instrument.

- [x] T003 [US1] Write the check for the 10 sharp keys and its planted substring search in tests/core_standalone/prompt_words_check.cpp (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)
- [x] T004 [US1] Use the newest reading in src/cli/main.cpp, src/shell/simple.cpp, src/gui/panels.cpp, `planWithFallback` in src/ai/ai.cpp and the offline plan in src/ai/provider/structured.cpp (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)

## Phase 4: User Story 2 - Whole words and their plurals still count (P1)

**Independent test**: the word table is read as stated.

- [x] T005 [US2] Write the word table (instruments, joined forms, mood, creativity, complexity, digits, hyphens, letters outside plain English) and its planted faults (plurals dropped, mood as substring) in tests/core_standalone/prompt_words_check.cpp (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)

## Phase 5: User Story 3 - The read-back tells the truth (P1)

**Independent test**: 30 made-up requests, equal instruments in plan and read-back.

- [x] T006 [US3] Use the newest reading and the compiler's own word list in src/ai/brief_readback.cpp and in `unsupportedPromptWords` in src/ai/ai.cpp (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)
- [x] T007 [US3] Write the 30 requests and the planted "only the planner corrected" in tests/core_standalone/prompt_words_check.cpp (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)

## Phase 6: User Story 4 - Stored work stays as it is (P1)

**Independent test**: an unmarked brief gives the earlier request; the recorded hashes do not move.

- [x] T008 [US4] Add the optional `reading` ("a whole number this version knows", 2 up to the newest reading, else `composer.brief.reading`), `markNewBrief` and `readingNote` in include/midigenesis/composer/brief.h and src/composer/brief.cpp, and name the field in src/cli/brief_options.cpp (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)
- [x] T009 [US4] Read a typed text as new and a file by its mark, and print the note and `reading_note`, in src/cli_ws/ws_cli.cpp (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)
- [x] T010 [US4] Pass the reading to the offline plan's mood through `PlanDefaults` in include/midigenesis/orchestration/plan_editing.h, include/midigenesis/orchestration/lead_composer.h, src/orchestration/llm_song_plan.cpp and src/orchestration/specialists/lead_composer.cpp (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)
- [x] T011 [US4] Mark a new or changed text and keep an opened one in src/gui/brief_panel.cpp and src/gui/brief_panel.h, with a case in tests/gui/test_brief_panel.cpp (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)
- [x] T012 [US4] Write the replay check (unmarked brief, marked brief, unknown mark, unchanged hash of a brief without the words) and the planted "new reading for a stored brief" in tests/core_standalone/prompt_words_check.cpp (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)

## Phase 7: Polish

- [x] T013 Describe the mark and the note in docs/cli/README.md (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)
- [x] T014 Run the new checks and the existing prompt, brief, read-back, composer, CLI and studio brief tests of quickstart.md; 0 recorded hashes change (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)

## Dependencies

T001 and T002 first. US1 and US2 need T002. US3 needs US2. US4 needs T002. T013 and T014 last. Nothing runs in parallel in practice, because
the checks share one file.

## Implementation strategy

First delivery: T001 to T005 (the planner). Then the read-back, then the stored briefs.

## Phase 8: Convergence

- [x] T015 Add the rows of the new tests (ai.prompt_whole_words, ai.prompt_readback_same_words, ai.prompt_whole_words_replay, ai.prompt_words_planted, cli.request_reading_whole_words(_planted), cli.request_reading_brief_mark(_planted)) to tests/test-audit.tsv (test_audit.cmake -DBLESS=ON after the build) per plan: Testing (partial) (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)
- [x] T016 Run the new checks, their planted runs and the existing prompt, brief, read-back and composer tests from the batch Q try build, and record the summary lines per SC-001..SC-004 (partial) (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)
