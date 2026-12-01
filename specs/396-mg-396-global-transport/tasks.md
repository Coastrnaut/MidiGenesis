# Tasks: MG-396 Global transport

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/transport-contract.md](contracts/transport-contract.md)
**Tests**: required (constitution V, test-first). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Register `core.shell_transport` (tests/shell.cmake) and `test_global_transport` RUN_SERIAL

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/shell_transport_check.cpp (fixed tempo/key/meter example; 2,000 random positions over 40 random tempo/meter maps vs a tick-stepping reference; owners; loop text; stale; loop range "selection, else whole song rounded up to whole bars"; empty song refused)
- [X] T003 Write tests/gui/test_global_transport.cpp (bar in the header outside the pages; button/menu/key equivalence for play, stop; 10 workspace/level switches while playing; return to start; seek; loop on/off and refusal; readout equals the core function; no automatic playback)
- [X] T004 Declare include/midigenesis/shell/transport_bar.h with a stub src/shell/transport_bar.cpp; record the failing core run in .autonomy/evidence/MG-396/red-phase.log

## Phase 3: User Story 1 - one transport in every workspace (P1)

- [X] T005 [US1] Implement src/gui/global_transport_bar.{h,cpp} and place it in the shell header (src/gui/studio_shell.cpp); playhead -> shared playhead

## Phase 4: User Story 2 - play, pause, stop, return to start, seek (P1)

- [X] T006 [US2] Dispatcher commands `actionPlay`/`actionStop` in src/gui/mainwindow.cpp (menu actions dispatch; keys unchanged); `actionTransportToStart` in the shell Transport menu

## Phase 5: User Story 3 - readout (P1)

- [X] T007 [US3] Implement transportReadout, keyAtBar, keyName in src/shell/transport_bar.cpp

## Phase 6: User Story 4 - loop (P2)

- [X] T008 [US4] Implement loopRange and `actionTransportLoop` (Ctrl+L, not-loaded refusal, selection from the classic timeline) in src/shell/transport_bar.cpp and src/gui/studio_shell.cpp

## Phase 7: Polish

- [X] T009 [P] keyboard.md rows (`actionTransportToStart`, `actionTransportLoop`); capability rows for the bar controls; ux_gui_inventory helper registration
- [X] T010 [P] Research note docs/round3/research/global-transport.md; sources S678, S679; research checks
- [X] T011 Release build, targeted ctest incl. transport regressions, Qt-free core build + core ctest; logs in .autonomy/evidence/MG-396/

## Dependencies

T001 -> T002-T004 (red) -> US3 (T007) -> US1 (T005) -> US2 (T006) -> US4 (T008) -> Polish.

## Implementation strategy

MVP = US1 + US3 (visible shared transport with an accurate readout).
