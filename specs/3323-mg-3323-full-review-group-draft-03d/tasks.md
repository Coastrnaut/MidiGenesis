# Tasks: MG-3323 Hook and theme return realised

**Input**: spec.md, plan.md, data-model.md, contracts/returns.md

## Phase 1: Setup

- [ ] T001 Add CTest rows backlog.mg3323.ac01_hook_return_located, backlog.mg3323.ac02_not_found_sections_searched, backlog.mg3323.ac03_label_only_not_found (program hook_return_check with case argument, PASS "hook_return_check <case>: OK") in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Declare ReturnEntry (name; kind "theme" or "hook"; found; bars "1-based, unique, ascending"; searched "section types, once each, song order"; summary) and planReturns(const Composition&, const HookRecurrenceReport&) in include/midigenesis/analysis/hook_recurrence.h

## Phase 3: User Story 1 - A returning hook is located (P1)

- [ ] T003 [US1] Implement planReturns in src/analysis/hook_recurrence.cpp: first place = earliest start (ties: lower track); later places start in a bar after its last bar; bars from tickToBar of start and end - 1; summary "found in bars a-b, c-d"; order themes then the measured hook
- [ ] T004 [US1] Check case ac01: hook bars 1-2 and 17-18 (8-bar verse/chorus/verse/chorus) found with bars 17, 18 and summary "found in bars 17-18", also with every tag removed, in tests/core_standalone/hook_return_check.cpp

## Phase 4: User Story 2 - Not found with sections searched (P1)

- [ ] T005 [US2] planReturns not-found summaries: "not found; searched verse, chorus", "not found; searched the whole song", "not checked: <reason>" in src/analysis/hook_recurrence.cpp
- [ ] T006 [US2] Check cases ac02 (once-played hook: not found; searched verse, chorus; no sections: the whole song) and ac03 (later notes tagged with the theme, other pitches: not found) in tests/core_standalone/hook_return_check.cpp

## Phase 5: Polish

- [ ] T007 hookRecurrenceJson adds "returns" after "declared_hook" (contracts/returns.md) in src/analysis/hook_recurrence.cpp; name the field in recurrenceCatalog output in src/cli/studio/studio_song_measure.cpp
- [ ] T008 Regenerate the studio catalogue reference and interface index if they change; run `^(backlog\.mg3323\.|backlog\.r8_316\.|cli\.studio.*recurrence|governance\.interface_index$)`

## Dependencies

T001-T002 first; T003 before T004; T005 before T006; T007 after T003/T005; T008 last.
