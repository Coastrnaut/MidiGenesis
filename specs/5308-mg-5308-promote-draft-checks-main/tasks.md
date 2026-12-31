# Tasks: Promote draft never takes a main that changed after the person saw it

**Input**: Design documents from `/specs/5308-mg-5308-promote-draft-checks-main/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/changed-main.md

**Tests**: asked for (test first). A box is ticked only from a reviewer's report or a test log.

**Format**: `[ID] [P?] [Story?] Description with file path`

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.mg_5308.* no. 3162 to 3169 Passed) Register the slots of `test_mg5308_changed_main` as `backlog.mg_5308.<name>` in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_mg5308_changed_main no. 1986, backlog.mg_5308.* no. 3162 to 3169 Passed) Test `placesInWords`, then `changedPlaces(seen, now)` in include/midigenesis/workspace/selective_merge.h and src/workspace/selective_merge.cpp: notes, tracks (added, removed, settings), chords, sections, locks, rules, plan and song settings; "other details of the song" when nothing else can be named
- [x] T003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_mg5308_changed_main no. 1986, backlog.mg_5308.* no. 3162 to 3169 Passed) `StudioDocument::mainSeen` and `sawMain` in src/gui/document.h and src/gui/document.cpp: "while main is shown: always the version shown; at a switch to another branch: the version left; after a promotion: its new version"; at the opening on another branch: main as it is then

## Phase 3: User Story 1 - The changed main is named before the draft goes in (P1)

**Goal**: no silent take. **Independent test**: `namesTheChangeAndMerges`.

- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_mg5308_changed_main no. 1986, backlog.mg_5308.* no. 3162 to 3169 Passed) Tests `namesTheChangeAndMerges`, `noKeepsMain`, `windowOnTheDraft`, `longListAndNoName` in tests/gui/test_mg5308_changed_main.cpp
- [x] T005 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_mg5308_changed_main no. 1986, backlog.mg_5308.* no. 3162 to 3169 Passed) `askMainChanged` (No is the default; 12 places, then the number of the others) and the status after a No in src/gui/session_controls_bar.h and src/gui/session_controls_bar.cpp
- [x] T006 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_mg5308_changed_main no. 1986, backlog.mg_5308.* no. 3162 to 3169 Passed) Compare and ask before the merge in src/gui/studio_shell.cpp

## Phase 4: User Story 2 - Main changes while a question is open (P2)

**Goal**: a yes counts only for the main it was about. **Independent test**: `mainChangesWhileAsked`.

- [x] T007 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_mg5308_changed_main no. 1986, backlog.mg_5308.* no. 3162 to 3169 Passed) Tests `mainChangesWhileAsked` and `mainChangesDuringThePlaces` in tests/gui/test_mg5308_changed_main.cpp
- [x] T008 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_mg5308_changed_main no. 1986, backlog.mg_5308.* no. 3162 to 3169 Passed) Ask again after the refusal of a main that moved; end when it hasn't moved, in src/gui/studio_shell.cpp

## Phase 5: User Story 3 - Nothing changed, nothing asked (P2)

**Goal**: no needless question. **Independent test**: `sameContentAsksNothing`.

- [x] T009 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_mg5308_changed_main no. 1986, backlog.mg_5308.* no. 3162 to 3169 Passed) Test `sameContentAsksNothing` in tests/gui/test_mg5308_changed_main.cpp; the rule itself is part of T006

## Phase 6: Polish

- [x] T010 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: docs/guides/ai-composer.md:402-403) Two sentences at Promote draft in docs/guides/ai-composer.md
- [x] T011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; the log: gate 32, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, test_mg5308_changed_main no. 1986, backlog.mg_5308.* no. 3162 to 3169 Passed) Build, then `ctest -R "mg_5308|journey_followups|safe_questions|mg_4704"` and the area tests on the merged tree; the log is named here

## Dependencies

- T001 to T003 first; T004 before T005 and T006; T007 before T008; T011 last.
- T002 and T003 touch different files and can go side by side, and so can T010. The rest is one path in one file.

## Implementation strategy

Story 1 alone closes the finding. Story 2 gives the refusal of today its name.
