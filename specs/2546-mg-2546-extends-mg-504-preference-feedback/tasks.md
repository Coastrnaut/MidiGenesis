# Tasks: Section-level preference between takes (MG-2546)

**Input**: spec.md, plan.md, data-model.md, contracts/section-preference.md
**Tests**: requested (test `backlog.r8_273.ac01`).

## Phase 1: Setup

- [X] T001 Confirm every whole-take reader goes through `activePreferences` or `preferenceSummary` (src/orchestration/comparison_journey.cpp, listening_import.cpp, revision_request.cpp, variants/variant_ranking.cpp) and record it in specs/2546-mg-2546-extends-mg-504-preference-feedback/research.md

## Phase 2: Foundational

- [X] T002 Add `section` to `PreferenceInput` and `PreferenceRecord`, `kMaxPreferenceSectionBytes = 64`, `activeSectionPreferences(song, task, section)` and a defaulted `section` parameter on `preferenceSummary` in include/midigenesis/orchestration/preference_feedback.h

## Phase 3: User Story 1 - section choices (P1)

- [X] T003 [US1] In src/orchestration/preference_feedback.cpp `recordPreference`: after the MG-504 checks, validate a set section ("1..64 bytes, no line break", a section label of both candidates' envelope score) with `orch.preference.section`; write `section` into the payload only when set
- [X] T004 [US1] In the scan, read `section` (absent = whole take); `activePreferences` returns whole-take records; `activeSectionPreferences` returns one section's; `preferenceSummary` counts the chosen kind and adds "for section <label>" to the text for a section

## Phase 4: User Story 2 - old choices and reset (P1)

- [X] T005 [US2] Keep reset over every active choice (noop check and retired count include section choices) in src/orchestration/preference_feedback.cpp

## Phase 5: Tests and polish

- [X] T006 Write tests/core_standalone/section_preference_check.cpp: two takes (sections verse, chorus) of one task, section choices for both, one whole-take choice; whole-take payload byte-identical to the MG-504 shape; refusals (unknown section, a section only one take has, 65-byte label, line break, agent) store nothing; old record without section read as whole take; reset of mixed and of section-only choices; planted fault (a reader that ignores the section filter) caught
- [X] T007 Register `backlog.r8_273.ac01` in tests/core/CMakeLists.txt, dropped row in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T008 Build mg_core_tests; run `^backlog\.r8_273\.ac01$|^core\.(preference_feedback|variant_ranking|revision_request|comparison_journey_standalone|preference_loop)$|^governance\.(interface_index|r6_test_honesty|gate_core_step_dropped_list)$`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008.
