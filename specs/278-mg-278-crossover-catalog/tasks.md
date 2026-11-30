# Tasks: MG-278 Crossover catalog

**Input**: Design documents from `specs/278-mg-278-crossover-catalog/`
**Tests**: requested (test-first)

## Phase 1: Setup

- [X] T001 Record the round-1 crossover behaviour and the reason for a separate API in specs/278-mg-278-crossover-catalog/research.md (FR-010)

## Phase 2: Foundational

- [X] T002 Declare CrossoverKind, NoteOrigin, ChordOrigin, ProvenanceSpan, CrossoverOptions ("track -1 = automatic"), CrossoverChild, crossoverKindName / crossoverKindFromName and crossoverWithProvenance in include/midigenesis/evolution/crossover_catalog.h (FR-001, FR-002)
- [X] T003 Write tests/unit/test_crossover_catalog.cpp before the implementation: parent fixtures (A; B same form other content; B with different form and key; B with different track order and an extra track), lock fixture and the slots below
- [X] T004 Build the test against the missing implementation and record .autonomy/evidence/MG-278/red-phase-build.log

## Phase 3: User Story 1 - Recombine at a musical unit (P1)

- [X] T005 [US1] Test slot `propertyAllKindsValid`: 5 kinds x 4 pairs x 25 seeds; child validates, keeps A's title/time map/key/sections, deterministic per seed (FR-003, FR-009, SC-001)
- [X] T006 [US1] Test slot `keyAndBarAlignment`: B in another key is transposed by the shortest interval; tiled mapping when B's section is shorter (FR-004)
- [X] T007 [US1] Test slot `kindSemantics`: section child has at least one B and one A section; rhythm keeps A's pitch order; harmonic replaces the section's chords; motif bar starts with A's first pitch (FR-005)
- [X] T008 [US1] Implement alignment (ppq/meter check, pairing, bar map, transposition) in src/evolution/crossover_catalog.cpp
- [X] T009 [US1] Implement section, phrase, rhythm, harmonic and motif units and insertion in src/evolution/crossover_catalog.cpp
- [X] T010 [US1] Implement repair (clip, octave fold, same-pitch overlap, velocity clamp, harmonic snap, motif scale snap), size check and validation in src/evolution/crossover_catalog.cpp (FR-006)

## Phase 4: User Story 2 - Provenance (P1)

- [X] T011 [US2] Test slot `provenanceExact`: one origin per child note and chord; A origins identical (or only the pitch differs when repaired); unrepaired B origins satisfy pitch = source + transpose, onset = source + shift, same duration (unless clipped -> repaired) and velocity; rhythm pitch-source rule; lineage metadata (SC-002)
- [X] T012 [US2] Implement origin, span and metadata recording in src/evolution/crossover_catalog.cpp

## Phase 5: User Story 3 - Locks and errors (P2)

- [X] T013 [US3] Test slot `locksPreserved`: locked A tracks / notes / chords / sections identical in children of all kinds over seeds (FR-007, SC-003)
- [X] T014 [US3] Test slot `typedErrors`: incompatible (ppq, meter), no_material (no role partner, empty B), locked (all A material locked), bad_options (track out of range or without a partner), unknown kind name (FR-008, SC-004)

## Phase 6: Polish

- [X] T015 [P] Add a crossover section to docs/evolution/mutation-catalog.md (kinds, alignment, repair, provenance, errors)
- [X] T016 Run test_crossover_catalog, test_evolution and test_campaign; tick tasks; commit `feat(mg-278): ...` (SC-005)
- [X] T017 Run the 8-step native gate on a clean tree; commit `chore(mg-278): native gate evidence ...`

## Dependencies

T002 -> T003 -> T004 -> T008 -> T009 -> T010 -> T012 -> T013/T014 -> T016 -> T017; T015 parallel.

## Implementation strategy

MVP = US1 + US2 together (validity and provenance are the acceptance); US3 completes it in the same commit.

## Phase 7: Convergence

- [X] T018 Add a test that a child above 200 000 notes is refused with crossover.size_limit in tests/unit/test_crossover_catalog.cpp per FR-008 (partial)
