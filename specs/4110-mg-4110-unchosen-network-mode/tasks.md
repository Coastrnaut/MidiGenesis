# Tasks: An unchosen network mode is said, never assumed (MG-4110)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/notes.md](contracts/notes.md)

## Phase 2: Foundational

- [X] T001 Add `bool networkModeStored(QSettings&)` (true when `network/mode` is present) and `void saveNetworkLists(QSettings&, const NetworkSettings&)` (allowlist and LAN servers only) in include/midigenesis/qt/netpolicy.h and src/qt/netpolicy.cpp
- [X] T002 Add `CliSendPreview::networkModeChosen` (bool, default true) and `CliStudioRoute::setModeChosenCheck(std::function<bool()>)`; prepare() fills the field, in include/midigenesis/qt/cli_studio_route.h and src/qt/cli_studio_route.cpp

## Phase 3: User Story 1 - the notes (P1)

- [X] T003 [US1] ModelManager: `modeStored_` read at start-up, the `networkModeUnchosen` note label with the contract text, shown only while unstored, in src/gui/panels.h and src/gui/panels.cpp
- [X] T004 [US1] Set the route's mode-chosen check from the window settings file in src/gui/ai_connection_wiring.cpp
- [X] T005 [US1] The `cliPreviewNetworkMode` line with the contract text when `networkModeChosen` is false, in src/gui/cli_send_preview.cpp

## Phase 4: User Story 2 - the pick stores (P1)

- [X] T006 [US2] setNetworkMode sets `modeStored_` and hides the note (the `activated` connection is MG-4104's), in src/gui/panels.cpp

## Phase 5: User Story 3 - lists store no mode (P1)

- [X] T007 [US3] persistNetwork calls saveNetworkLists while `modeStored_` is false, saveNetworkSettings otherwise, in src/gui/panels.cpp

## Phase 6: Tests and close

- [X] T008 Window test tests/gui/test_unchosen_network_mode.cpp: notes shown on a fresh file; pick the shown Offline stores it, the route's offline check refuses `net.offline` with 0 programs started, also after a restart (a second window on the same file); add and remove a host and a LAN server stores no mode; old route goes on (offline check false). Planted faults MG_PLANT_4110_NO_NOTE, MG_PLANT_4110_PICK_NOT_STORED, MG_PLANT_4110_SAVE_ALL as a patch in the scratchpad
- [X] T009 Build (re-configure for the new test file), run, run each planted fault, fill plan Results
- [X] T010 Run /speckit-converge and record its table in specs/4110-mg-4110-unchosen-network-mode/tasks.md

- [X] T011 Drop the host/LAN clause from MG-4104's refusal and align the three texts with the panel names (FR-007), in src/qt/cli_studio_route.cpp, src/gui/cli_send_preview.cpp, src/gui/panels.cpp

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001, SC-001 | T001, T003, T008 |
| FR-002, SC-001 | T002, T004, T005, T008 |
| FR-003, SC-002 | T006, T008 |
| FR-004, SC-003 | T001, T007, T008 |
| FR-005 | T008 (second window) |
| FR-006, SC-004 | T008, T009 |
| FR-007 | T011 |

## Dependencies

T001 and T002 first ([P] with each other); T003-T007 after them; T008 after T003-T007; T009 when the build tokens allow; T010 last.
MVP: US1 (the notes) alone already tells the person the truth.

## Phase 7: Convergence

- [X] T012 Assert in tests/gui/test_unchosen_network_mode.cpp pickStoresOffline that the net.offline message names "Models > Network mode" and no longer says "LAN server" per FR-007 (partial)
