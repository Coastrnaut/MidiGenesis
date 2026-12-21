# Tasks: Prompt fields honoured or announced (MG-2603, part 1 of 2)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/prompt-fields.md

## Phase 1: Setup

- [X] T001 Add TempoWord, tempoWordsInPrompt, applyTempoWords, the TempoResolution word fields ("set only by applyTempoWords") and ConstraintSet durationText/meterText ("the prompt text that stated it, \"\" when none") in include/midigenesis/ai/ai.h

## Phase 2: User Story 1 - Tempo words (P1)

- [X] T002 [US1] Implement tempoWordsInPrompt (whole word; first used, later ones named) and applyTempoWords (slow = tempoMin, fast = tempoMax, moderate = tempoDefault of the chosen preset) in src/ai/ai.cpp
- [X] T003 [US1] Announce the tempo word with the preset band in tempoAnnouncement in src/ai/ai.cpp
- [X] T004 [US1] Read tempo words in requestFrom before planFromConstraints and print the "not used" notice in src/cli/main.cpp, and mirror requestFrom in generateLikeCli in src/evolution/lab_commands.cpp

## Phase 3: User Story 2 - Every field announced (P1)

- [X] T005 [US2] Record durationText and meterText in compilePrompt in src/ai/ai.cpp
- [X] T006 [US2] Print the metre and length lines (stated, default, overridden by a flag) between the tempo and preset lines in src/cli/main.cpp

## Phase 4: User Story 3 - Lowercase keys (P1)

- [X] T007 [US3] Accept a lowercase note with a joined accidental after the key context words in currentKeys in src/ai/ai.cpp and document it in include/midigenesis/ai/ai.h

## Phase 5: Tests and polish

- [X] T008 Add cli.prompt_fields.* (tempo slow/fast/moderate, stated wins, flag wins, whole words, all fields, defaults, lowercase key, unknown genre, flags win) in tests/cli/CMakeLists.txt
- [X] T009 Add key cases X22-X25 and three controls in tests/core_standalone/prompt_key_check.cpp
- [X] T010 Build midigenesis and mg_core_tests; run `ctest -R "^(cli\.prompt_|cli\.aliases|cli\.generate|cli\.r6_studio_lab_commands|regression\.x1_census|core\.prompt_|core\.ai)"`; record results in research.md

## Dependencies

T001 first; US1-US3 independent; T008-T010 last.

## Implementation notes

- 12 tests `cli.prompt_fields.*` added; core.prompt_key gains X22-X25 and three controls; all pass.
- Changed output: only `generate --prompt` (new metre and length lines, tempo-word lines, newly read lowercase keys) and
  the lab P-text/P-hint arms for prompts with tempo words (they mirror generate). No golden or pinned hash changed.
- Split: part 2 (cultural-scope statement, weight profiles shown, alias page generated with a stale check, derived and
  neutral profiles with calibration examples) needs a new id from the lead.
