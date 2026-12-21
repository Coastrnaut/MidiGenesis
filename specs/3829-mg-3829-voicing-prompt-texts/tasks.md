# Tasks: The texts for the AI say that VOICING changes the chords (MG-3829)

**Input**: design documents in `specs/3829-mg-3829-voicing-prompt-texts/`

## Phase 1: Setup

- [x] T001 Register `core.prompt_voicing_text` in tests/core/CMakeLists.txt and tests/resources (core-step list row)

## Phase 2: User Story 1 - The AI may use VOICING (P1)

**Goal**: corrected texts and versions 5 to 7. **Independent test**: `core.prompt_voicing_text`, part "corrected".

- [x] T002 [US1] Write tests/core_standalone/prompt_voicing_text_check.cpp: the newest version of every registered text and the composed versions 5, 6, 7 hold no sentence of the contract's list; the reference names VOICING with its five values; each new text equals its older one but for the VOICING words; a planted old sentence is found; the longest composed text (version 6) stays within 13,600 bytes (FR-006)
- [x] T003 [US1] Add the five new texts and their composition to src/orchestration/prompt_kit.cpp and versions 5, 6, 7 to include/midigenesis/orchestration/llm_song_plan.h
- [x] T004 [US1] Correct the sentence in src/mgl/examples.cpp and the two hashes with their history in include/midigenesis/mgl/examples.h; regenerate tests/resources/generated/reference/mgl/model-reference.md
- [x] T005 [US1] Range 1 to 7 of `--plan-prompt` in src/cli/studio/studio_song.cpp, docs/cli/README.md and the generated CLI reference

## Phase 3: User Story 2 - Old requests stay explainable (P1)

**Goal**: older texts unchanged, default 2. **Independent test**: `core.prompt_voicing_text`, part "unchanged".

- [x] T006 [US2] In tests/core_standalone/prompt_voicing_text_check.cpp compare every text registered before with its recorded hash, and the default version with 2
- [x] T007 [US2] Add the new pins to tests/core_standalone/prompt_kit_check.cpp and songwriter_guide_check.cpp (old pins untouched) and the new range to tests/cli/studio/song/plan_prompt_check.cpp

## Phase 4: Polish

- [x] T008 Put the old sentence back in each new text, record the failing test in quickstart.md, restore the code
- [ ] T009 List every changed text with old and new hash in quickstart.md and run the prompt, language, command line and MCP tests

## Dependencies

T001 and T002 before T003 to T005; T006 with T002; T007 after T003; T008 and T009 last. T004 and T005 touch different files and can be done side by side.

## Implementation strategy

User Story 1 is the smallest useful step; User Story 2 guards it and is delivered with it.
