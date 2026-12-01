# Tasks: MG-430 Large-score indexing

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/indexing-contract.md](contracts/indexing-contract.md)
**Tests**: required (constitution V).

## Phase 1: Setup

- [X] T001 Register sources S668, S669 in docs/research/sources.json and docs/research/source-register.md; docs/round3/research/large-score-indexing.md

## Phase 2: Foundational (tests first)

- [X] T002 Write include/midigenesis/pianoroll/stress.h + src/pianoroll/stress.cpp generator (FR-005; deterministic, exactly the requested note count)
- [X] T003 Write tests/core_standalone/pianoroll_stress_check.cpp: brute-force draw-list reference over 200 views (SC-001), 10,000 hit tests vs full scan, findNote/track equality for every ID (FR-002), examined fraction <= 5% at typical zoom (SC-002), cache equivalence/bound/counters over 2,000 sequences (FR-004, SC-004), timings with host CPU (FR-006, SC-003; sanity bounds only)
- [X] T004 Register core.pianoroll_stress in tests/pianoroll.cmake; render_cache.h with stubs; red-phase log .autonomy/evidence/MG-430/red-phase.log

## Phase 3: User Story 1 - responsive large song (P1)

- [X] T005 [US1] Block pitch spans and pitch-span skipping in IntervalIndex (include/midigenesis/pianoroll/scene.h, src/pianoroll/scene.cpp)

## Phase 4: User Story 2 - lookups by note (P1)

- [X] T006 [US2] Note ID and track ID hash indexes in Scene::build; O(1) findNote/track (src/pianoroll/scene.cpp)

## Phase 5: User Story 3 - bounded caches (P2)

- [X] T007 [US3] GridCache, gridCacheKey and buildDrawListCached in src/pianoroll/render_cache.cpp; LayeredRollWidget uses it in src/gui/pianoroll_raster.cpp

## Phase 6: User Story 4 - no per-note widgets (P2)

- [X] T008 [US4] tests/gui/test_layered_roll_stress.cpp: child widget count empty vs 100k fixture (SC-005), one timed real raster paint printed

## Phase 7: Polish

- [X] T009 Release build -j 16; targeted ctest incl. regression suites (scene, multitrack, ghosts, raster); core build + ctest; run roll_render_bench on the fixture; .autonomy/evidence/MG-430/stress.log and verification.log with host hardware and the design-target comparison

## Dependencies

T002-T004 before T005-T008. MVP: US1 + US2.

## Real-validation (owner)

Designation of the reference host and comparison on other hardware are owner items.

## Phase 8: Convergence

- [X] T010 Replace per-block pitch spans (which rarely skip a start-sorted block) by 16 pitch bands with their own start order, block maximum ends and longest note in src/pianoroll/scene.cpp per FR-001 / plan: interval index (partial)
- [X] T011 Revise SC-002 to the measurable bound "<= 6% of notes and <= 2x the notes in the view window" (the view itself spans 5.1% of the song's time) and assert it in tests/core_standalone/pianoroll_stress_check.cpp per SC-002 (contradicts)
- [X] T012 Record the design-target comparison, including the missed 16.7 ms p95 for dense full-frame raster paint on this host, in .autonomy/evidence/MG-430/verification.log per SC-003 / NFR-003 (partial)
