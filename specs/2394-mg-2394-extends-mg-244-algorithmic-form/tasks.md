# Tasks: Form-template preview names what the song keeps (MG-2394)

**Input**: spec.md, plan.md, data-model.md, contracts/template-preview-kept.md
**Tests**: requested (backlog.r8_121.ac01)

## Phase 1: Setup

- [ ] T001 Confirm core.arrangement_templates passes before the change (tests/arrangement.cmake)

## Phase 2: Foundational

- [ ] T002 Add `struct KeptFeatures { preset ("none" when absent or empty), key, tempoBpm (nearest whole BPM of the tempo at tick 0), meterNumerator, meterDenominator, tracks }` and `TemplateAdaptation::kept` in include/midigenesis/arrange/templates.h

## Phase 3: User Story 1 - See that a form template keeps my song's preset (P1)

**Goal**: the preview's second line names what the alternative keeps. **Independent test**: backlog.r8_121.ac01.

- [ ] T003 [US1] Write the planted test (funk song, D minor, 100 BPM, 4/4, 3 tracks with programs; the five MG-244 form templates; a no-preset song; a one-track song; a 3/4 template; determinism; alternative keeps preset, key, tempo, metre, programs) in tests/core_standalone/mg2394_template_keeps_preset_check.cpp, printing "mg2394_template_keeps_preset_check: OK"
- [ ] T004 [US1] Register backlog.r8_121.ac01 (mg_core_tests driver, PASS_REGULAR_EXPRESSION, TIMEOUT 300) in tests/arrangement.cmake
- [ ] T005 [US1] Fill `kept` from the song in adaptToTemplate in src/arrange/templates.cpp
- [ ] T006 [US1] Print "Kept from the song: preset P, key K, tempo T BPM, metre N/D, instruments of M tracks" (singular "1 track") as line 2 of TemplateAdaptation::text() in src/arrange/templates.cpp

## Phase 4: Polish

- [ ] T007 Add dropped-list / honesty rows when governance requires them
- [ ] T008 Build mg_core_tests; run `^(backlog\.r8_121\.ac01|core\.arrangement_templates)$`; confirm a planted revert (no kept line) fails the new test

## Dependencies

T001 -> T002 -> T003/T004 -> T005 -> T006 -> T007 -> T008.

## Implementation Strategy

MVP = US1 (the whole feature).
