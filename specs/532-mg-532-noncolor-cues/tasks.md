# Tasks: MG-532 Noncolor cues

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cues.md, quickstart.md
**Tests**: requested (test-first). Red phase: the core audit reports the clip lock gap before the render fix.

## Phase 1: Setup

- [X] T001 Record the source revision and the baseline (clips draw no lock cue) in .autonomy/evidence/MG-532/README.md

## Phase 2: Foundational

- [X] T002 Declare the contract in include/midigenesis/timeline/cues.h and implement cueCatalog, cueDefects, cueBoard, clipOutline and markerOutline in src/timeline/cues.cpp, with clipOutline initially returning the current render behaviour (None for both) so the audit can show the gap
- [X] T003 [P] Write tests/core_standalone/noncolor_cues_check.cpp (3 categories, every surface, (surface, state) unique, 0 defects, planted duplicate detected, render.cpp clip and marker outlines equal clipOutline/markerOutline, board has one tile per state) and register core.noncolor_cues in tests/timeline.cmake
- [X] T004 Build and run core.noncolor_cues before the fix; save .autonomy/evidence/MG-532/red-phase.log (expected: defect timeline.clip unlocked/locked)

## Phase 3: User Story 1 - Locks without colour (P1)

- [X] T005 [US1] clipOutline(true) = Dashed; buildTimelineDrawList in src/timeline/render.cpp draws locked lane clips and clips with locked notes with clipOutline and label-ink stroke, markers with markerOutline

## Phase 4: User Story 2 - Proposals and layers (P1)

- [X] T006 [US2] Catalogue the roll note proposal/layer states via roll::cuesFor, lane selection (None/Thin/Thick) and overlay status words in src/timeline/cues.cpp

## Phase 5: Rendered simulation

- [X] T007 [P] Write tests/gui/test_noncolor_cues.cpp: paint cueBoard with paintDrawList offscreen in light, dark and high contrast; per surface, per tile pair, per view (normal, protan, deutan, tritan via roll::labView; greyscale L*) at least 0.5% of pixels with ΔE >= 10; print minima; planted identical pair fails; ArrangementTimelineView of a song with a locked track draws dashed clips

## Phase 6: Polish

- [X] T008 [P] docs/round3/ux/noncolor-cues.md (cue table per surface, method, measured minima, limits); docs/round3/research/mg-532-noncolor-cues.md; S391 and S427 informs MG-532 (sources.json, register, review); capability-map note for arrangementTimelineView
- [X] T009 Release build, targeted ctest (noncolor_cues, timeline, accessible_arrangement, ux.*, docs.*, governance.*), core-only build and core tests; logs in .autonomy/evidence/MG-532/

## Optional real validation (owner)

- Review of the board and the studio by a person with a colour-vision deficiency; not automated, not claimed.

## Dependencies

T002-T004 before T005; T005-T006 before T007; T009 last.
