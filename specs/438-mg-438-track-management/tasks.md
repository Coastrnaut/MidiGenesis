# Tasks: MG-438 Track management

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/track-ops.md, quickstart.md
**Tests**: required (constitution V, test-first). Real validation: none (no listening, device or provider claim).

## Phase 1: Setup

- [X] T001 Add the research note docs/round3/research/mg-438-track-management.md, S571 (new) and S505 (adds MG-438) to docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md
- [X] T002 Declare the API in include/midigenesis/arrange/track_ops.h (names: "trimmed of spaces and tabs; 1..64 bytes; no characters below 0x20"; group "0..64 bytes, no control characters"; program 0..127)

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/track_ops_check.cpp and register `core.track_ops` in tests/arrangement.cmake
- [X] T004 Build to record the red phase in .autonomy/evidence/MG-438/red-phase-build.log
- [X] T005 Add `Track::group` to include/midigenesis/core/score.h, serialized in src/core/score.cpp as `"group"` only when non-empty (FR-007)

## Phase 3: User Story 1 - Organise without losing identity (P1)

- [X] T006 [US1] Implement renameTrack, moveTrack, setTrackGroup and trackGroups in src/arrange/track_ops.cpp
- [X] T007 [US1] Tests: ids unchanged, undo exact through UndoHistory, name/group validation, locked rename refused, reorder and group allowed on locked tracks, fixture JSON byte-identical without groups, group JSON round trip (SC-001, SC-002, SC-004)

## Phase 4: User Story 2 - Removal with confirmation (P1)

- [X] T008 [US2] Implement prepareRemoval / removeTrack (fingerprint- and track-bound) in src/arrange/track_ops.cpp (FR-004, FR-005)
- [X] T009 [US2] Tests: missing, wrong-track and stale confirmations refused with the song unchanged; locked refused; removal + undo exact; removed id never reissued (SC-003)

## Phase 5: User Story 3 - Add and instrument (P2)

- [X] T010 [US3] Implement addTrack (channel choice, drums on index 9, shared-channel notice) and setTrackInstrument in src/arrange/track_ops.cpp
- [X] T011 [US3] Tests: channel choice table, unique increasing ids, locked instrument refused, bad program refused

## Phase 6: User Story 4 - Colour (P3)

- [X] T012 [US4] Implement setTrackColor (hex, contrast via roll::checkCustomColor, TrackLayerModel::setColor) in src/arrange/track_ops.cpp
- [X] T013 [US4] Tests: low-contrast refused with layers unchanged, accepted colour stored by id, nullopt resets, unknown track refused

## Phase 7: Studio panel (FR-009)

- [X] T014 Write tests/gui/test_track_manager_panel.cpp: accessible names (namingDefects), keyboard rename/move/group, removal cancel vs confirm through the confirmer hook, one undo step each, locked refusal text, colour refusal text
- [X] T015 Implement src/gui/track_manager_panel.{h,cpp} (`TrackManagerPanel`, not docked; QMessageBox with "Remove track"/"Cancel", Cancel default)
- [X] T016 Add capability-map rows for the new undocked controls in docs/round3/ux/capability-map.md

## Phase 8: Polish

- [X] T017 Release build, targeted and regression ctest (core.track_ops, test_track_manager_panel, test_core_model, regression.*, oracle.*), Qt-free core build and core ctest; logs and README in .autonomy/evidence/MG-438/
- [X] T018 Run research, architecture and UX capability checks

## Dependencies

Setup -> tests (red) -> schema -> US1 -> US2 -> US3 -> US4 -> panel -> polish. MVP: US1 + US2.
