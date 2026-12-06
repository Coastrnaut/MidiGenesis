# Tasks: MG-886 Offline prose tempo reader reads "beats per minute" and never defaults silently

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/song-create-warning.md](contracts/song-create-warning.md), [quickstart.md](quickstart.md)
**Tests**: requested by the spec (SC-001..SC-004).

## Phase 1: Setup

- [X] T001 Confirm the trace: `studio song create` -> baseDraft -> composer::planDraftFromBrief -> toPlanBrief ->
  composer::tempoFromText in src/composer/brief.cpp, and that src/ai/ai.cpp (prompt grammars) is not on the path

## Phase 2: Foundational

- [X] T002 Declare `struct TempoPhrase {std::string text; double value;}` and
  `std::vector<TempoPhrase> tempoPhrasesNotUsed(std::string_view)` in include/midigenesis/composer/brief.h (value
  "outside 20..300 (kMinBriefTempo..kMaxBriefTempo)")

## Phase 3: User Story 1 - every common form is read (P1)

**Independent test**: `core.r6_prose_tempo_units`, `cli.r6_brief_robustness`

- [X] T003 [US1] Write tests/core_standalone/r6_prose_tempo_units_check.cpp: the 7 forms of SC-001 (`N bpm`, `N BPM`,
  `NBPM`, `N-bpm`, `N beats per minute`, `N beats a minute`, `tempo N`) plus `tempo: N`, `tempo of N`, `bpm N`,
  `Tempo 124 BPM` (one phrase) and mixed case, N in {20, 124, 300}; prints `r6_prose_tempo_units_check: OK`
- [X] T004 [US1] Register `core.r6_prose_tempo_units` in tests/CMakeLists.txt after core.r6_smf_plausibility
  (mg_test_program, mg_core, PASS_REGULAR_EXPRESSION, TIMEOUT 300)
- [X] T005 [US1] Extend composer::tempoFromText in src/composer/brief.cpp: unit `beats per minute` / `beats a minute`
  (case-insensitive, words separated by spaces) after a number, keyword `tempo` with optional `:`, `=`, `of` before a
  number; existing forms unchanged
- [X] T006 [US1] Add to tests/r6/metamorphic/plan_path/robustness_cli.cmake: read `totals.tempo.silent_defaults`
  from report-1.json and FATAL_ERROR unless it is 0

## Phase 4: User Story 2 - an unusable tempo is announced (P1)

**Independent test**: `core.r6_prose_tempo_units` (not-used cases), contract check in the same test binary's text

- [X] T007 [US2] Add not-used cases to tests/core_standalone/r6_prose_tempo_units_check.cpp: `tempo 2`,
  `900 beats per minute`, `3 bpm` reported with text and value; `3 bpms`, `a 1990s pop song`, bare `tempo`,
  `v2bpm`, `.5 bpm` report nothing and read nothing
- [X] T008 [US2] Implement tempoPhrasesNotUsed in src/composer/brief.cpp with the same matching as tempoFromText
- [X] T009 [US2] In src/cli/studio_song.cpp after `baseDraft(in)`: when the brief has no structured tempo and
  tempoFromText(prompt) is empty, push `tempo phrase '<text>' not used (outside 20..300 BPM); the plan uses <N> BPM`
  to inv.warnings for each not-used phrase (contracts/song-create-warning.md)
- [X] T010 [US2] Add one step to tests/r6/metamorphic/plan_path/robustness_cli.cmake: `studio song create --until
  plan --json` on a fresh project with a brief whose prose says `tempo 2`; require the warning text in `warnings`

## Phase 5: User Story 3 - historical results unchanged (P2)

- [X] T011 [US3] Run `core.prompt_tempo` and `core.composer_brief` unchanged (no edits to src/ai or their tests)

- [X] T015 [US1] Read English number words before a unit (numberWordsAt in src/composer/brief.cpp) and add the cases
  to tests/core_standalone/r6_prose_tempo_units_check.cpp (the first run of cli.r6_brief_robustness left one silent
  default: main-08-p07, `one hundred fifty-four beats per minute`)

## Phase 6: Polish

- [X] T012 Document the forms and the warning in docs/cli/README.md (studio song create) with an MG-886 change note
- [X] T013 Regenerate the command catalog and action audit if the CLI text changed; expected unchanged
- [X] T014 Build, run the SC-004 line plus core.prompt_tempo and core.composer_brief; keep the log in
  .autonomy/evidence/MG-886/

## Dependencies

T002 before T005/T008; T003-T004 before T005 (tests first); US1 before US2 (shared matcher); US3 after both.

## Parallel examples

T003 and T006 touch different files [P]; T012 can be written beside T009.

## Strategy

MVP is US1 (the reader reads the forms); US2 adds the announcement; US3 is the regression guard.
