# Tasks: Promote draft never takes a main that changed after the person saw it

**Input**: Design documents from `/specs/5308-mg-5308-promote-draft-checks-main/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/changed-main.md

**Tests**: asked for (test first). A box is ticked only from a reviewer's report or a test log.

**Format**: `[ID] [P?] [Story?] Description with file path`

## Phase 1: Setup

- [ ] T001 Register the slots of `test_mg5308_changed_main` as `backlog.mg_5308.<name>` in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Test `placesInWords`, then `changedPlaces(seen, now)` in include/midigenesis/workspace/selective_merge.h and src/workspace/selective_merge.cpp: notes, tracks (added, removed, settings), chords, sections, locks, rules, plan and song settings; "other details of the song" when nothing else can be named
- [ ] T003 `StudioDocument::mainSeen` and `sawMain` in src/gui/document.h and src/gui/document.cpp: "while main is shown: always the version shown; at a switch to another branch: the version left; after a promotion: its new version"; at the opening on another branch: main as it is then

## Phase 3: User Story 1 - The changed main is named before the draft goes in (P1)

**Goal**: no silent take. **Independent test**: `namesTheChangeAndMerges`.

- [ ] T004 [US1] Tests `namesTheChangeAndMerges`, `noKeepsMain`, `windowOnTheDraft`, `longListAndNoName` in tests/gui/test_mg5308_changed_main.cpp
- [ ] T005 [US1] `askMainChanged` (No is the default; 12 places, then the number of the others) and the status after a No in src/gui/session_controls_bar.h and src/gui/session_controls_bar.cpp
- [ ] T006 [US1] Compare and ask before the merge in src/gui/studio_shell.cpp

## Phase 4: User Story 2 - Main changes while a question is open (P2)

**Goal**: a yes counts only for the main it was about. **Independent test**: `mainChangesWhileAsked`.

- [ ] T007 [US2] Tests `mainChangesWhileAsked` and `mainChangesDuringThePlaces` in tests/gui/test_mg5308_changed_main.cpp
- [ ] T008 [US2] Ask again after the refusal of a main that moved; end when it hasn't moved, in src/gui/studio_shell.cpp

## Phase 5: User Story 3 - Nothing changed, nothing asked (P2)

**Goal**: no needless question. **Independent test**: `sameContentAsksNothing`.

- [ ] T009 [US3] Test `sameContentAsksNothing` in tests/gui/test_mg5308_changed_main.cpp; the rule itself is part of T006

## Phase 6: Polish

- [ ] T010 [P] Two sentences at Promote draft in docs/guides/ai-composer.md
- [ ] T011 Build, then `ctest -R "mg_5308|journey_followups|safe_questions|mg_4704"` and the area tests on the merged tree; the log is named here

## Dependencies

- T001 to T003 first; T004 before T005 and T006; T007 before T008; T011 last.
- T002 and T003 touch different files and can go side by side, and so can T010. The rest is one path in one file.

## Implementation strategy

Story 1 alone closes the finding. Story 2 gives the refusal of today its name.
