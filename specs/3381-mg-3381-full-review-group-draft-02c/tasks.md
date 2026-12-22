# Tasks: MG-3381 Bare tonic keeps the mode unspecified

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/key-line-contract.md

## Phase 1: Setup

- [ ] T001 Keep specs/3381-mg-3381-full-review-group-draft-02c/RESUME.md current while the id is open; delete it in the last commit

## Phase 2: Foundational

- [ ] T002 Add `bool modeStated = false;` to `KeyResolution` in include/midigenesis/ai/ai.h ("`stated == false` implies `modeStated == false`"; comment names MG-3381)
- [ ] T003 In compilePrompt (src/ai/ai.cpp) copy `stated.front().modeStated` into `c.keyResolution.modeStated`; the resolution text for a bare tonic reads `key E major (tonic stated "in E"; mode not stated, major by default)`

## Phase 3: User Story 1 - bare tonic not shown as stated major (P1)

**Independent test**: backlog.mg3381.ac01_bare_tonic_mode_unstated and the two amended CLI tests pass.

- [ ] T004 [US1] keyAnnouncement in src/ai/ai.cpp prints `prompt key: <key> (tonic stated "<text>"; mode not stated, major by default)` when `modeStated` is false
- [ ] T005 [US1] Mode `modesource` in tests/core_standalone/prompt_key_check.cpp: every bare-tonic entry of the expected-key list and the MG-2603 lowercase forms records mode not stated, every mode-word/short-form entry records stated; Round1 always stated; the plan and MIDI bytes are identical with the flag flipped
- [ ] T006 [US1] Register backlog.mg3381.ac01_bare_tonic_mode_unstated in tests/core/CMakeLists.txt
- [ ] T007 [US1] Amend cli.prompt_key_bare and cli.prompt_fields.lowercase_key expected text in tests/cli/CMakeLists.txt (FR-005)

## Phase 4: User Story 2 - stated mode beats the preset default (P1)

**Independent test**: backlog.mg3381.ac02_stated_mode_beats_preset passes.

- [ ] T008 [US2] In the same check, mode `modesource presets`: for every built-in preset, a prompt stating the mode opposite to its default key's mode plans with the stated key, marked stated
- [ ] T009 [US2] Register backlog.mg3381.ac02_stated_mode_beats_preset in tests/core/CMakeLists.txt

## Phase 5: Polish

- [ ] T010 Build mg_core_tests and midigenesis; run `^(backlog\.mg3381\.|core\.prompt_key|cli\.prompt_key_|cli\.prompt_fields\.)`
- [ ] T011 Planted fault (all keys mode stated) caught by ac01 and the two CLI tests; revert
- [ ] T012 Regenerate the interface index only if a new public literal appears (none expected); test honesty unchanged (mg_core_tests already listed)

## Dependencies

T002 -> T003 -> T004 -> T005..T009 -> T010 -> T011 -> T012. US1 and US2 share the check file, so they run in order.

## Strategy

MVP is US1 (the one ask); US2 is a named proof of existing behaviour.
