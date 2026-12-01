# Tasks: MG-409 Track layer model

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/layers-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Register S426 in docs/research/sources.json and docs/research/source-register.md, add the Cubase page as an excluded candidate, write docs/round3/research/track-layer-model.md; run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.pianoroll_layers` (PASS_REGULAR_EXPRESSION `pianoroll_layers_check: OK`) in tests/pianoroll.cmake

## Phase 2: Foundational

- [X] T003 Declare `TrackLayer`, `isHexColor`, `TrackLayerModel` per contracts/layers-contract.md in include/midigenesis/pianoroll/layers.h
- [X] T004 Write tests/core_standalone/pianoroll_layers_check.cpp covering US1-US4: 1,000 random operations leave `toJson(song).dump()` byte-identical; hide active moves to next visible editable (wrapping) or 0; refusals (unknown track, hidden active, colour not matching "^#[0-9A-Fa-f]{6}$", newer version, malformed documents, duplicate track IDs, more than 4,096 layers) leave the model unchanged; mute/solo/lock unchanged by hiding and muted tracks stay visible; rename + song reorder + saveProject/loadProject + JSON document reopen in a temp dir keep every setting; renderOrder drives MG-407 draw list and hit tests (hidden not drawn, non-editable not hit under AllEditable)
- [X] T005 Stub src/pianoroll/layers.cpp and record the failing run in .autonomy/evidence/MG-409/red-phase.log

## Phase 3: User Story 1 - visible/editable/active (P1)

- [X] T006 [US1] Implement `fromSong`, `find`, `setVisible` (active fallback), `setEditable`, `setActive` (0 clears; errors pianoroll.unknown_track, pianoroll.layer_hidden), `renderOrder` in src/pianoroll/layers.cpp

## Phase 4: User Story 2 - visibility is not mute (P1)

- [X] T007 [US2] Ensure no layer operation reads or writes `Track::muted`, `solo`, `locked` or `Composition::metadata` (reviewed in src/pianoroll/layers.cpp; asserted by T004)

## Phase 5: User Story 3 - stable across rename/reorder/reopen (P1)

- [X] T008 [US3] Implement `reconcile` (keep, append new as visible+editable, drop missing; `pianoroll.duplicate_track_id` leaves the model unchanged) and `toJson`/`fromJson` (kind "mg.trackLayers", version 1; errors pianoroll.layers_version, pianoroll.layers_malformed; unknown fields ignored; active must be 0 or a visible layer) in src/pianoroll/layers.cpp

## Phase 6: User Story 4 - order and colour (P2)

- [X] T009 [US4] Implement `move` (clamped index, others keep relative order) and `setColor` (optional "#RRGGBB"; pianoroll.color_malformed) in src/pianoroll/layers.cpp

## Phase 7: Polish

- [X] T010 Release build -j 16; ctest -R "core.pianoroll_|test_layered_roll_raster"; core-only build and ctest; save .autonomy/evidence/MG-409/verification.log (Debug not built by the agent per owner speed rules)

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> US4 -> Polish; T001 parallel with T002-T004.

## Implementation Strategy

MVP = US1 + US3 (layer state that survives reopen); US2 is an invariant asserted by tests; US4 completes the model.
