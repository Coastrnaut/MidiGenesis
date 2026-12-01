# Tasks: MG-411 Multi-track renderer

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/multitrack-render-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 [P] Register S501 (Logic Pro: View multiple MIDI regions in the Piano Roll Editor) and add MG-411 to S426 informs in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/multi-track-renderer.md; run `python -I scripts/research_check.py`
- [X] T002 [P] Register CTest `core.pianoroll_multitrack` (PASS `pianoroll_multitrack_check: OK`, argument = fixture path) in tests/pianoroll.cmake

## Phase 2: Foundational

- [X] T003 Declare `DrawnNote`, `drawnNotes`, `topDrawnNoteAt`, `drawnNotesText` per contracts/multitrack-render-contract.md in include/midigenesis/pianoroll/drawlist.h; stub them in src/pianoroll/drawlist.cpp
- [X] T004 Write tests/core_standalone/pianoroll_multitrack_check.cpp: 4-track fixture song (track 4 hidden, track 2 active, overlapping notes across tracks), compare `drawnNotesText` with tests/fixtures/pianoroll/multitrack_drawn_notes.txt (format "header `mg.drawnNotes v1 <width>x<height> active=<id>` then `<paintIndex> <G|A> t<trackId> n<noteId> <x> <y> <w> <h>`", LF); `--write-fixture <path>` mode
- [X] T005 Record the failing run in .autonomy/evidence/MG-411/red-phase.log

## Phase 3: User Story 1 - all visible tracks, active in front (P1)

- [X] T006 [US1] Add assertions in tests/core_standalone/pianoroll_multitrack_check.cpp: every visible in-view note drawn exactly once, hidden/absent tracks never, active notes after all context notes, context tracks in layer order; same-style tracks (theme giving two tracks an identical colour) still stack in layer order (SC-004)
- [X] T007 [US1] Add the per-track batch barrier in src/pianoroll/drawlist.cpp (`Builder::barrier()` before each track)

## Phase 4: User Story 2 - note identity (P1)

- [X] T008 [US2] Implement `drawnNotes`, `topDrawnNoteAt`, `drawnNotesText` in src/pianoroll/drawlist.cpp; generate and commit tests/fixtures/pianoroll/multitrack_drawn_notes.txt via `--write-fixture` and review it by hand against the fixture song
- [X] T009 [US2] Assert front-most drawn note equals `hitTest(..., HitPolicy::AllEditable).top` (all layers editable) for every pixel of the fixture view and a random 8-track 2,000-note song; determinism (two builds equal); empty song yields no identities
- [X] T010 [US2] Add `multiTrackPixelFixture` to tests/gui/test_layered_roll_raster.cpp: render the fixture offscreen, at interior points of each drawn note and of overlaps compare the QImage pixel with the source-over composite of covering fills in paint order computed from the draw list

## Phase 5: User Story 3 - layer model drives the view (P2)

- [X] T011 [US3] Add `setLayerModel` and `setTrackPalette` to src/gui/pianoroll_raster.h/.cpp; add `widgetUsesLayerModel` in tests/gui/test_layered_roll_raster.cpp (order equals `renderOrder()`, active drawn in front, hidden not drawn, song unchanged)

## Phase 6: Polish

- [X] T012 Update specs/407-mg-407-render-architecture/contracts/pianoroll-render-contract.md note on batching (per-track runs, MG-411)
- [X] T013 Release build -j 16; `ctest -R "core\.pianoroll_|test_layered_roll_raster"`; core-only build and ctest; save .autonomy/evidence/MG-411/verification.log

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish. T001 and T002 parallel.

## Implementation Strategy

MVP = US1 + US2 (the acceptance fixture); US3 completes the view integration in the same commit set.
