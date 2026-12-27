# Tasks: MG-4134 A brief's tempo in words, its refusals, its corrections and its note values are read right

**Input**: Design documents from `specs/4134-mg-4134-brief-text-read-right/`
**Tests**: requested (spec SC-001..SC-006); each check has a planted fault that it must reject.

## Phase 1: Setup

- [X] T001 Register `ai.prompt_spoken_tempo`, `ai.prompt_refusals`, `ai.prompt_tempo_corrections`, `ai.prompt_tempo_readers_agree` and `ai.prompt_tempo_replay` (modes of prompt_words_check) in tests/core/CMakeLists.txt and tests/governance/gate_core_step/core-step-dropped-tests.tsv, and the CLI case `cli.request_reading_spoken_tempo` (plus `_planted`) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `readSpokenTempoWords` (contracts/reading3.md §1) in include/midigenesis/ai/number_words.h and src/ai/number_words.cpp
- [X] T003 Give the current tempo reader the request reading in src/ai/ai.cpp (`statedTemposInPrompt` keeps its two-argument form for every earlier caller)

## Phase 3: User Story 1 - A tempo said the way musicians say it (P1)

**Independent test**: the tempo table gives the stated tempi.

- [X] T004 [US1] Use `readSpokenTempoWords` for reading 3 in the number-word branch of the tempo reader in src/ai/ai.cpp
- [X] T005 [US1] Write the tempo table ("one forty BPM", "one eighty bpm", "one seventy-four beats per minute", "forty BPM", "one hundred forty bpm", "ninety bpm", "one forty-five bpm", "two ten bpm", "one forty" without a unit) and the planted earlier reading in tests/core_standalone/prompt_words_check.cpp

## Phase 4: User Story 2 - A refused part is not added (P1)

**Independent test**: refusal rows state no refused part and give one line each.

- [X] T006 [US2] Skip refused instrument words and add the refusal line (contracts/reading3.md §3) for reading 3 in `compilePrompt` in src/ai/ai.cpp
- [X] T007 [US2] Add `notes` (refusal and correction lines) to the read-back, its JSON key only when not empty and the text lines "read-back note: ...", in include/midigenesis/ai/brief_readback.h and src/ai/brief_readback.cpp
- [X] T008 [US2] Write the refusal rows ("ambient without an arpeggio", "lo-fi beat without drums", "drums and no bass", "without a doubt, heavy drums", "not too much bass", "no drums but drums later") with the planted "refusal ignored" in tests/core_standalone/prompt_words_check.cpp

## Phase 5: User Story 3 - A correction wins (P1)

**Independent test**: correction rows give the corrected tempo.

- [X] T009 [US3] Read a correction after a stated tempo (contracts/reading3.md §2) for reading 3 in the tempo reader in src/ai/ai.cpp, without the several-tempi line for it
- [X] T010 [US3] Write the correction rows ("120 bpm, no, 126", "at 100 bpm, sorry, 104 bpm", "90 bpm, I mean 96", "100 bpm then 120 bpm", "120 bpm, no drums", "120 bpm, no, 126, no, 128") with the planted "first wins" in tests/core_standalone/prompt_words_check.cpp

## Phase 6: User Story 4 - Note values stay note values (P1)

- [X] T011 [US4] Add "Funk at 100 BPM with 1/16 hats" (4/4 at 100) to the metre table of MG-3952 in tests/core_standalone/prompt_words_check.cpp

## Phase 7: User Story 5 - Stored briefs replay unchanged (P1)

**Independent test**: unmarked and 2-marked briefs with the three forms replay byte for byte and get the note.

- [X] T012 [US5] Give `tempoFromText` a reading (reading 3: the prompt compiler's tempo), use the brief's own in `toCompositionBrief`, `toPlanBrief` and `planDraftFromBrief`, and let `markNewBrief` also compare the tempo, in include/midigenesis/composer/brief.h and src/composer/brief.cpp
- [X] T013 [US5] Name the tempo and refusal differences in `earlierReadingDifferences` (contracts/reading3.md §5) in src/ai/ai.cpp
- [X] T014 [US5] Write the studio-versus-command-line tempo check (20 requests, planted "only one reader corrected") and the replay check (unmarked, marked 2, planted "new reading for a stored brief") in tests/core_standalone/prompt_words_check.cpp
- [X] T015 [US5] Write the person's-way case spoken_tempo (`midigenesis generate --prompt ... --read-back --json`: 140 BPM, a refusal note, a corrected tempo; planted earlier reading) in tests/cli/request_reading.cmake

## Phase 8: User Story 6 - The adherence contract describes the key rule in use (P3)

- [X] T016 [US6] Rewrite the key-evidence rule (tonic_and_mode, tonic_and_pitch_class_set, the statuses) in docs/lab/engineering/rounds/round6/contracts/adherence.md

## Phase 9: Polish

- [X] T017 Describe the spoken tempo, corrections, refusals and the read-back notes in docs/cli/README.md
- [ ] T018 Build the named targets after the gate and run quickstart.md's tests; 0 recorded hashes change

## Dependencies

MG-3948 and MG-3952 first (mark, reading 3). T001-T003, then US1; US2 and US3 need T003; US5 needs US1-US3; US4 and US6 stand alone.
All checks share tests/core_standalone/prompt_words_check.cpp and tests/cli/request_reading.cmake, so nothing runs in parallel.

## Implementation strategy

First delivery: US1 (the tempo a hundred off). Then refusals and corrections, then the studio reader and stored briefs, then the docs.

## Phase 10: Convergence

- [X] T019 Add the rows of the new tests (ai.prompt_tempo, ai.prompt_refusal, ai.prompt_correction, ai.prompt_tempo_agree, ai.prompt_tempo_replay, cli.request_reading_spoken_tempo(_planted)) to tests/test-audit.tsv (test_audit.cmake -DBLESS=ON after the build) per plan: Testing (partial)
- [X] T020 Run the new checks, their planted runs and the existing prompt, brief, read-back and composer tests from the batch Q try build, and record the summary lines per SC-001..SC-006 (partial)

## Phase 11: the reader's findings of 22 December

- [X] T021 [US3] Write the red rows first: "techno at 130 BPM, no 808 drums", "120 bpm, no 16 bar intro", "make that 32 bars" and twelve more typed texts, each also read by the studio's reader (FR-004), and the planted reader that takes any number after a correction word, in tests/core_standalone/prompt_words_check.cpp
- [X] T022 [US3] Count a correction only with a tempo unit or at the end of its phrase, from 20 to 300 BPM (tempoCorrection in src/ai/ai.cpp)
- [X] T023 Build once with every fix of the branch and run ai.prompt_tempo_corrections, ai.prompt_tempo_readers_agree and ai.prompt_words_planted
- [ ] T024 [US2] Write the red checks first: a brief's refusal and correction lines (briefNotes in tests/core_standalone/prompt_words_check.cpp, planted "a brief says nothing"; studio song create --brief and compose --brief in tests/cli/request_reading.cmake case spoken_tempo)
- [ ] T025 [US2] Add ai::requestNoteLines (one rule with the read-back) and composer::requestNotes, and show them on studio song create --brief (src/cli/studio/studio_song.cpp) and midigenesis_ws compose --brief (src/cli_ws/ws_cli.cpp)
- [X] T026 [US3] Write the red rows first: "no 140 bpm stuff", "no, make that", "no wait", a sentence end, "a hundred and twenty bpm", "not 140 bpm, 90 bpm" and more in tests/core_standalone/prompt_words_check.cpp
- [X] T027 [US3] Words of correction in any sequence and across a sentence end; "no" or "not" before a tempo refuses it; a number not taken is named (tempoCorrection, currentTempi, compilePrompt in src/ai/ai.cpp; readSpokenTempoWords in src/ai/number_words.cpp); show the request notes in the brief panel (src/gui/brief_panel.cpp)

## Phase 12: Convergence

- [ ] T028 [US2] Apply the refusal rule to named instruments (src/ai/instrument_requests.cpp, src/ai/ai.cpp), with test rows for every catalogued name with "without" and "no", and for "without electric bass", per FR-002 and SC-002 (contradicts)
- [ ] T029 [US2] Count a refusal only when nothing but blanks or one hyphen stands between the words, with the row "120 bpm, no, drums up front", per FR-002 (partial)
- [ ] T030 Run the recorded plan and MIDI hash checks and name the log, per SC-005 (partial)
- [ ] T031 [US3] Name a correction in number words that is not taken ("one twenty bpm, no, one twenty-six"), per FR-003 (partial)
