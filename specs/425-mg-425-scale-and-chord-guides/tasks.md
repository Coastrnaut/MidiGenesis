# Tasks: MG-425 Scale and chord guides

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/guides-contract.md](contracts/guides-contract.md), [research.md](research.md)
**Tests**: Required (test-first, Round 3 rules).

## Phase 1: Setup

- [X] T001 Register `core.pianoroll_guides` in tests/pianoroll.cmake (tests/gui/test_layered_roll_guides.cpp via the gui glob)

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/pianoroll_guides_check.cpp: fixed examples (C major then A minor at bar 3; Dm7 G7 Cmaj7), region rules ("start < end", "pitchClasses sorted, distinct, 0..11"), unknown scale
- [X] T003 Record the red-phase log in .autonomy/evidence/MG-425/red-phase.log
- [X] T004 Create include/midigenesis/pianoroll/guides.h and src/pianoroll/guides.cpp (`harmonyRegions`, `withGuides`, `describeGuides`)

## Phase 3: User Story 1 - Scale guide (P1)

- [X] T005 [US1] Randomized >= 1,000 songs with key changes: guide rectangles vs a per-column brute-force reference in tests/core_standalone/pianoroll_guides_check.cpp

## Phase 4: User Story 2 - Chord guide (P1)

- [X] T006 [US2] Randomized progressions (overlaps, zero length, missing classes) vs the reference; labels per region, in tests/core_standalone/pianoroll_guides_check.cpp

## Phase 5: User Story 3 - Disable option (P1)

- [X] T007 [US3] Off -> identical draw list (digest) to `buildDrawList`; on -> identical note rectangles; every guide batch patterned or outlined, in tests/core_standalone/pianoroll_guides_check.cpp

## Phase 6: User Story 4 - Widget (P2)

- [X] T008 [US4] Write tests/gui/test_layered_roll_guides.cpp (K/J toggles, off equals baseline digest, accessible text, song unchanged)
- [X] T009 [US4] `setGuideSettings`, `guideSettings`, K/J keys, accessible text in src/gui/pianoroll_raster.h and src/gui/pianoroll_raster.cpp

## Phase 7: Polish

- [X] T010 [P] Sources S618, S619 and docs/round3/research/scale-and-chord-guides.md; `python -I scripts/research_check.py`
- [X] T011 Release build + targeted ctest, core-only build + core ctest (-j 16); logs in .autonomy/evidence/MG-425/
- [X] T012 Commit MG-425

## Dependencies

T001 -> T002 -> T003 -> T004 -> US1 -> US2 -> US3 -> US4 -> T011 -> T012; T010 parallel.

## Optional real validation (not claimed)

- Colour-vision review by people; screenshots of the guides in the app. Not performed.
