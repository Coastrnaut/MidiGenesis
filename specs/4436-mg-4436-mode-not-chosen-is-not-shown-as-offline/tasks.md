# Tasks: A network mode that was not chosen is not shown as Offline (MG-4436)

**Input**: Design documents from `specs/4436-mg-4436-mode-not-chosen-is-not-shown-as-offline/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/texts.md

**Tests**: written first. They read the list of the real main window and pick its entries with the keys a person uses.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - A new user sees that no mode was chosen (P1)

**Goal**: the list and every message name no mode that nobody chose.

**Independent Test**: new settings, read the Models panel.

- [ ] T001 [US1] Test `listSaysNotChosenYet`: new settings, the list shows "Not chosen yet", also as its description, also after a host was added and removed and after a restart; it is no entry; Claude Code is still prepared; opening and closing the list stores nothing (FR-001, FR-002, FR-005, FR-007), tests/gui/test_unchosen_network_mode.cpp
- [ ] T002 [US1] Test `messagesNameNoMode`: with new settings the reasons, the status, the refusal of an address and the visible texts of the panel do not say that the mode is Offline; with a chosen Offline the old words are there (FR-004, SC-001), tests/gui/test_unchosen_network_mode.cpp
- [ ] T003 [US1] One function decides what the list shows; the sentence above the list, src/gui/panels.h, src/gui/panels.cpp
- [ ] T004 [US1] The reasons and the status, src/gui/panels.cpp; the refusals, src/qt/netpolicy.cpp, src/gui/ai_connection.cpp; "Offline stopped the run" only for a chosen Offline, src/gui/mainwindow.cpp
- [ ] T005 [US1] The older test reads the new reason (MG-139 part), tests/gui/test_studio.cpp
- [ ] T006 [P] [US1] The guides say "Not chosen yet" (FR-008), docs/guides/privacy-security.md, docs/guides/ai-composer.md

## Phase 4: User Story 2 - Choosing Offline really chooses it (P1)

**Goal**: one pick stores and shows a mode.

**Independent Test**: pick each entry with new settings, then restart.

- [ ] T007 [US2] Test `firstPickIsStoredAndShown`: from "Not chosen yet" each of the three modes is picked with the keyboard; it is stored and shown, the note is gone, also after a restart; with Offline Claude Code is refused (FR-003, SC-002, SC-003), tests/gui/test_unchosen_network_mode.cpp
- [ ] T008 [US2] The older tests start from "Not chosen yet": `pickStoresOffline`, tests/gui/test_unchosen_network_mode.cpp; `noStoredModeOldRoute`, tests/gui/test_offline_stops_claude_code.cpp
- [ ] T009 [US2] A list without a selected entry stores nothing, src/gui/panels.cpp

## Phase 5: Polish

- [ ] T010 Planted fault `planted-4436-unchosen-shown-as-offline.patch`: exactly T001, T007 and T008 fail, src/gui/panels.cpp
- [ ] T011 Planted fault `planted-4436-messages-say-offline.patch`: exactly T002 and T005 fail, src/gui/panels.cpp, src/qt/netpolicy.cpp
- [ ] T012 The tests of the changed areas and of lists, guides and rules pass with current programs, tests/gui/test_unchosen_network_mode.cpp

## Dependencies & Execution Order

T001 and T002, then T003 to T006; T007 and T008, then T009; then T010 to T012. T009 is in the function of T003.

## Parallel Example

T006 beside T004.

## Implementation Strategy

Both stories change the same list and are built together.

## Phase 6: Convergence

- [ ] T013 Add test cases for the two FR-004 rows no test checks: a local model offered before a choice is refused with "the network mode is Offline or was not chosen yet, and no other mode was agreed to; nothing was changed" (src/gui/ai_connection.cpp:236), and a Composer run that ends because hosts were changed before a choice says "The network settings changed while the run was going." and not "Offline stopped the run" (src/gui/mainwindow.cpp:675), in tests/gui/test_unchosen_network_mode.cpp per FR-004 (partial)
