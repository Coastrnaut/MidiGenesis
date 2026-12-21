# Tasks: The prompt compiler names the words it does not support (MG-2207)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/unsupported-words.md

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2207-mg-2207-rs-004-residual-compileprompt-src-ai-ai-cpp-544-640-emits-on/ (done, next step, commands)

## Phase 2: Tests first (FR-009)

- [X] T002 [US1] Add modes `unsupported` and `unsupported-planted` to tests/core_standalone/prompt_key_check.cpp: a fixed prompt list with expected words (unsupported words, none, repeats in other case, genre phrase words, combined words "120 bpm"/"E minor", substring reads "darkness"), the exact notice text, the empty notice, the 2,000-word limit, and the plan/key/tempo notes equal to the plan without the feature path; the same mode also runs the cases against the planted fault (notice replaced by "") and fails unless the planted run fails on every case with words; `unsupported-planted` runs only the planted side
- [X] T003 [US1] Register backlog.cap_0566.ac01_name_unsupported_prompt_words beside core.prompt_key in tests/core/CMakeLists.txt, row in tests/governance/gate_core_step/core-step-dropped-tests.tsv (`mg_core_tests prompt_key_check unsupported`, PASS_REGULAR_EXPRESSION "prompt_key_check: OK")

## Phase 3: User Story 1 - the notice beside the plan (P1)

- [X] T004 [US1] Declare `unsupportedPromptWords`, `unsupportedWordsNotice` and `FallbackReport::unsupportedNote` in include/midigenesis/ai/ai.h with the word and notice rules of data-model.md ("notice: unsupported words ignored: \"w1\", \"w2\""; "" when none; "notice: prompt too long to check for unsupported words" over 2,000 words)
- [X] T005 [US1] Implement both functions in src/ai/ai.cpp (reading fingerprint of FR-004, blanking with `x`, word-alone check, common-word list, matched genre phrase words, first-written dedupe) and set `rep.unsupportedNote` in planWithFallback on the offline path only
- [X] T006 [US1] Print the notice after the key and tempo lines in `generate --prompt` in src/cli/main.cpp; no project metadata (FR-006, FR-007)

## Phase 4: Polish

- [ ] T007 Build mg_core_tests and the CLI; run `^(backlog\.cap_0566\.ac01_name_unsupported_prompt_words|core\.prompt_key|core\.prompt_tempo)$` and the cli suite through the test token; run the planted mode and see it fail
- [ ] T008 Regenerate/check the interface index and test honesty if needed (no new program, no new CLI command: expected no change); delete RESUME.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008. No parallel tasks (one subsystem).

## Implementation strategy

MVP is US1 (the only story): core functions and report first, then the CLI line.
