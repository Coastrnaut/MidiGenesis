# Tasks: MG-2522 Extends MG-465 Composer accessibility

**Input**: specs/2522-mg-2522-extends-mg-465-composer-accessibility/ (plan, spec, research, data-model, contracts)
**Tests**: requested by the ledger (backlog.r8_249.ac01..ac03 with planted variants).

## Phase 1: Setup

- [X] T001 Create tests/gui/test_composer_accessibility_ext.cpp (Qt Test, offscreen) with the six slots of contracts/tests.md and a helper that reads the window's alert history

## Phase 2: User Story 1 - lock state in note names (P1)

- [X] T002 [US1] Add `RegionLockState regionLockState(const std::vector<RegionLock>&, const NoteItem&)` to include/midigenesis/pianoroll/accessible_notes.h and src/pianoroll/accessible_notes.cpp (Qt-free): protected when the lock covers the track, its kinds include notes and [start, start + max(duration, 1)) overlaps [lock.start, lock.end); full (aspect all) wins, then first by id; words per FR-001
- [X] T003 [US1] In src/gui/pianoroll_accessible.cpp refreshRollAccessibility: read the song's region locks once (unreadable: none), append ", " + words to the name of each protected note, and set states.locked for full locks after naming
- [X] T004 [US1] Slots lockStateNames and lockStateNamesPlanted (4 cases; planted: names from describeNote alone)

## Phase 3: User Story 2 - roll refusal announced (P1)

- [X] T005 [US2] Add AlertKind::Edit (every refusal announced, like AiChange) and `QString rollRefusalNextStep(const QString& code, const QString& message)` to src/gui/accessible_alerts.h/.cpp
- [X] T006 [US2] Add `QString describeRollNote(const LayeredRollWidget&, StableId)` to src/gui/pianoroll_accessible.h/.cpp (describeNote with the note's wording and states)
- [X] T007 [US2] In src/gui/mainwindow.cpp connect the layered roll's editRefused to the alert center: "<message> Selected: <note words>. <next step>" (no Selected part when nothing is selected), assertive
- [X] T008 [US2] Slots refusalAnnounced and refusalAnnouncedPlanted (Alt+Shift+Left on a selected one-tick note; focus, selection and cursor unchanged; refused twice gives two alerts)

## Phase 4: User Story 3 - approval refusal and narrow tab strip (P2)

- [X] T009 [US3] Add signal `refused(const QString&)` to src/gui/approval_inbox_panel.h; emit it in decide() on failure with "Not approved: <reason>. Choose Refresh to read the inbox again, then decide the items that still wait." ("Not rejected" for Reject)
- [X] T010 [US3] Connect it in src/gui/studio_shell.cpp's approvals host to the alert center (Approval, assertive)
- [X] T011 [US3] Slots approvalAndNarrowTabs and approvalAndNarrowTabsPlanted (composer pane 320 px; the Right arrow on the focused tab bar over every tab, current tab visible; decided-elsewhere item approved again)

## Phase 5: Polish

- [X] T012 Register backlog.r8_249.ac01..ac03 and _planted in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 600) and the glob's test_composer_accessibility_ext with TIMEOUT 900
- [X] T013 Build mg_core_tests and mg_studio_tests through the token; run `^backlog\.r8_249\.`, test_composer_accessibility*, test_layered_roll_accessibility, test_accessible_alerts, test_approval*, governance interface_index and r6_test_honesty; name any golden changed

## Dependencies

T001 first; US1 (T002->T003->T004), US2 (T005, T006 -> T007 -> T008), US3 (T009 -> T010 -> T011) in the same test file, sequential; T012, T013 last.

## Implementation strategy

MVP: US1. Then US2, US3.
