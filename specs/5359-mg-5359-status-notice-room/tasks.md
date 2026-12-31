# Tasks: The status bar keeps room for a short notice

**Input**: Design documents from `specs/5359-mg-5359-status-notice-room/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/notice-room.md, quickstart.md

**Tests**: written before the code (lead's order).

Boxes stay open until a reviewer's report or a test log (tick rule).

## Phase 1: Setup

- [x] T001 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: research.md:3-14) Measure the notice and every field at 100, 150, 200 and 225 % and record the numbers in specs/5359-mg-5359-status-notice-room/research.md

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_text_scale no. 2137, test_status_bar_settles no. 2110 Passed) Declare `setStatusBarStepsAside`, `statusBarAside` and the changed rules in src/gui/status_bar_fit.h (contract 6, 7, 8)

## Phase 3: User Story 1 - Read a short notice at large text (P1)

**Goal**: the notice is whole at the four sizes.

**Independent Test**: `test_text_scale`, and the notice cases of `test_status_bar_settles`.

- [ ] T003 [P] [US1] Red test: at 100, 150, 200 and 225 % "Saved version 12." fits before the first field in tests/gui/test_text_scale.cpp
- [ ] T004 [P] [US1] Red tests: a notice shortens and then moves fields aside in the given order and only as many as needed; at most half of the bar; low rank first in tests/gui/test_status_bar_settles.cpp (contract 1, 2)
- [x] T005 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_text_scale no. 2137, test_status_bar_settles no. 2110 Passed) Count the notice and the size grip in the need, and move ranked fields aside in src/gui/status_bar_fit.cpp (contract 1, 2, 3)
- [x] T006 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_status_bar_settles no. 2110, test_storage_status no. 2111, test_studio_backup no. 2116 Passed) Ranks: backup 0 unless a backup failed in src/gui/mainwindow.cpp, free space 1 unless space is low in src/gui/storage_status.cpp, transport 2 in src/gui/transport_status.cpp
- [x] T007 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_text_scale no. 2137, test_status_bar_settles no. 2110 Passed) Leave labels that are aside out of `clippedText` in src/gui/text_scale.cpp (contract 8)

## Phase 4: User Story 2 - The fields come back (P1)

**Goal**: no field stays away.

**Independent Test**: the coming-back cases of `test_status_bar_settles`.

- [ ] T008 [US2] Red tests: back at the end of the notice, after the time, with the focus; an aside field stays visible for Qt with its name and Tab stop; a new notice starts the time again; without a notice nothing changes; a field that its owner hides while aside comes back whole when shown; the bar settles with a field aside in tests/gui/test_status_bar_settles.cpp (contract 3, 4, 5)
- [x] T009 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_status_bar_settles no. 2110 Passed) The ten seconds, the end of the notice and the focus start a fit, and all three are in the fit key in src/gui/status_bar_fit.cpp (contract 3, 5)

## Phase 5: Polish

- [ ] T010 Run test_text_scale, test_status_bar_settles, test_connection_status_indicator and the tests of the storage, transport and backup labels by name; record the result in the commit message
- [ ] T011 A person looks at a real window at 225 % (quickstart.md step 3)
- [ ] T012 The lead's step before the gate: renew the generated lists and record MG-5359 in .autonomy/ledger.json

## Dependencies & Execution Order

T001 → T002 → T003 and T004 (parallel, two files) → T005 → T006, T007 → T008 → T009 → T010 → T011, T012.

## Implementation Strategy

US1 alone would leave fields away for as long as a notice stays, so US1 and US2 join together.

## Phase 6: Convergence

- [x] T013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_storage_status no. 2111, test_studio_backup no. 2116 Passed) Check in tests/gui/test_storage_status.cpp and tests/gui/test_studio_backup.cpp that the free-space label with too little space and the backup label after a failed backup do not take part in stepping aside, and do so otherwise per US2/AC4 (partial)

## Phase 7: Ruling 551

- [x] T014 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; red: C:/GIT/MidiGenesis-tmp/closeout/mg5359-ruling551-red-3f2c6f8193.log; green: C:/GIT/MidiGenesis-tmp/closeout/mg5359-ruling551-green-3d96d61602.log and gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_ai_activity_view no. 1753 Passed) Red test: with one approval waiting and a long notice, the AI button shows "AI: 1 to approve" in full in tests/gui/test_ai_activity_view.cpp (contract 9)
- [x] T015 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_ai_activity_view no. 1753 Passed) The AI button's short text is its full text while approvals wait in src/gui/ai_activity_view.cpp (contract 9)
