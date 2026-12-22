# Tasks: Album arc, the deciding pair (MG-1421 part 1)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-album-arc-deciding-pair.md
**Tests**: requested (AC-4 names `cli.studio.album_arc_deciding_pair`).

## Phase 1: Setup

- [ ] T001 Add test mode `deciding` to the G146 foreach in tests/core/CMakeLists.txt (`deciding:album_arc_deciding_pair`) and a sorted row for `cli.studio.album_arc_deciding_pair` in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational (core, Qt-free)

- [ ] T002 Add `OrderFailureSite {rule, from, to}` and `orderFailureSites(profile, readings, margin)` to include/midigenesis/composer/album.h and src/composer/album.cpp, beside orderFailures/riseScore/archScore with the same comparisons; rule names: opener, alternates, tempo_peak, closer_calmer, closer_not_weakest, neighbours, rise_fall, arch_fall_before_peak, arch_rise_after_peak, arch_peak_at_end; pairs per spec Clarifications; site count = profile score
- [ ] T003 Add `ArcDecidingPair` and `arcDecidingPair(album, readings, profile, seed)` plus `arcDecidingPairJson(album, pair)` to include/midigenesis/composer/album_metrics.h and src/composer/album_metrics.cpp: same compared orders as arcBaseline; chosen = album order if it reaches the best score, else the first best order; next = first compared order with the lowest score above the chosen score; deciding site = first next-order site whose (rule, from id, to id) occurs more often than in the chosen order's sites; null members and the "no deciding pair" statement when no next order exists

## Phase 3: User Story 1 - Why this order and not the next one (P1)

**Goal**: `studio album arc --order-profile P --deciding-pair` names the deciding rule and adjacent pair.
**Independent test**: `cli.studio.album_arc_deciding_pair`.

- [ ] T004 [US1] Add flag `deciding-pair` (param `deciding_pair`, boolean) and output member `deciding_pair` to src/cli/studio/studio_album_arc.cpp; only with a profile and orders > 0; output unchanged without it
- [ ] T005 [US1] Add mode `deciding` (energy order taken from the planned ENERGY values the test writes; all songs share notes and velocities) to tests/cli/studio/album_g146/album_g146_check.cpp: three songs with planned ENERGY 0.2/0.9/0.5 (album order low, high, middle), rise-v1; check members, an independent recomputation from the report's track energies (pair adjacent in next order, fails the rule there, not in the chosen order), site count = score for every order under all 3 profiles, default output byte-identical with and without the flag minus `deciding_pair`, a one-track album gives the no-next-best statement, and 2 planted reports (scores only; a pair that also fails in the chosen order) rejected
- [ ] T006 [US1] Build mg_core_tests, midigenesis_ws, midigenesis and run `cli.studio.album_arc_deciding_pair` plus the arc goldens

## Phase 4: Polish

- [ ] T007 Run cmake/regen_generated.cmake (command-catalog.md, cli-reference.md, studio.py api block, interface-index.json, parity report) and check the interface index shows 0 defects and test honesty is OK
- [ ] T008 Run the targeted regex (album, studio catalog, cli parity/reference, interface_index, r6_test_honesty, gate_core_step)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 (shared files; no parallel tasks).

## Implementation Strategy

MVP is US1 (the only story). Part 2 (AC-3, album panel) is another slot's.
