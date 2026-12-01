# Tasks: MG-428 Playhead synchronization

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/playhead-contract.md](contracts/playhead-contract.md)
**Tests**: required (constitution V).

## Phase 1: Setup

- [X] T001 Register sources S664, S665 in docs/research/sources.json, docs/research/source-register.md; docs/round3/research/playhead-synchronization.md

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/pianoroll_playhead_check.cpp: conversion vs a rational oracle over 10,000 positions and tempo maps (FR-001, SC-001), round trip and clamps; follow simulation 5,000 updates with random manual navigation (FR-003, FR-004, SC-002), resume rules, gesture deferral; overlay commands/culling (FR-005); texts (FR-008)
- [X] T003 Register core.pianoroll_playhead in tests/pianoroll.cmake; header + stub; red-phase log .autonomy/evidence/MG-428/red-phase.log

## Phase 3: User Story 1 - see where playback is (P1)

- [X] T004 [US1] Implement tickAtSeconds, secondsAtTick, appendPlayheadOverlay, playheadText in src/pianoroll/playhead.cpp
- [X] T005 [US1] Roll setPlayhead/playhead and overlay drawing in src/gui/pianoroll_raster.h/.cpp

## Phase 4: User Story 2 - follow until I scroll (P1)

- [X] T006 [US2] Implement FollowController in src/pianoroll/playhead.cpp
- [X] T007 [US2] Roll: F key, follow on update, manual horizontal navigation hooks (Shift/Ctrl wheel, keyboard zoom, Ctrl+Page, Z/X) in src/gui/pianoroll_raster.cpp

## Phase 5: User Story 3 - loop region (P2)

- [X] T008 [US3] Ctrl+L / Ctrl+Shift+L signals from the selection span in src/gui/pianoroll_raster.cpp; bridge forwards to TransportService::setLoop

## Phase 6: User Story 4 - seek (P2)

- [X] T009 [US4] Shift+double-click and G seek signals; bridge src/gui/pianoroll_transport.h/.cpp (song owner only, stale/nothing-loaded status, 33 ms timer while playing)
- [X] T010 [US1-US4] tests/gui/test_layered_roll_playhead.cpp: snapshot -> playhead, preview owner ignored, one request per gesture, Shift+wheel suspends follow, F resumes, 1,000 updates with a recording sink = 0 edits and identical song bytes (FR-007, SC-003, SC-004)

## Phase 7: Polish

- [X] T011 Release build -j 16, targeted ctest incl. navigation and transport suites, core build + ctest; .autonomy/evidence/MG-428/verification.log

## Dependencies

T002-T003 before T004+; T004/T006 before T005/T007; T009 after T005. MVP: US1 + US2.

## Real-validation (optional, owner)

Listening while watching the playhead on real audio output is owner-only and not claimed.

## Phase 8: Convergence

- [X] T012 Measure and print the handling time of the 1,000 playhead updates in tests/gui/test_layered_roll_playhead.cpp and copy it to the verification log per NFR-002 (partial)
