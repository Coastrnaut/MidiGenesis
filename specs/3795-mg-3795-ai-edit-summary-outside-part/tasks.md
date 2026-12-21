# Tasks: Outside changes in the AI edit summary (MG-3795)

**Input**: plan.md, spec.md, data-model.md, contracts/

## Phase 1: User Story 1 - I see what the AI changed beyond what I asked (P1)

- [X] T001 [US1] Core checks of the rule (section and instrument, only one of them, none, whole song, unknown word, "bass drum") on replies/global_pitch.txt in tests/core/test_ai_verbs.cpp
- [X] T002 [US1] Offscreen slot `changesOutsidePartListed` (mock global change; summary read before Apply; nothing applied) in tests/gui/test_ai_verbs_gui.cpp, registered as `backlog.cap_0247.ac05_changes_outside_part_listed` in tests/qt/CMakeLists.txt
- [X] T003 [US1] `namedPart(sentence, song)` in src/ai/verbs.cpp and src/ai/verbs_internal.h
- [X] T004 [US1] `VerbCheck::requestedPart` and `outsidePart` in include/midigenesis/ai/verbs.h, filled in the whole-song check in src/ai/verb_reply.cpp
- [X] T005 [US1] Preview lines of the contract in src/gui/ai_verb_preview.cpp

## Phase 2: Polish

- [X] T006 Build; run both tests, `ai_verbs` (request fixtures unchanged), `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T003 -> T004 -> T005 -> T001, T002 -> T006. One story; the MVP is the whole feature.
