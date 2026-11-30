# Tasks: MG-165 MGL corpus

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/corpus.md
**Tests**: required (test-first; red phase recorded before the corpus and pins exist)

## Phase 1: Setup

- [X] T001 Create tests/fixtures/mgl/corpus/{songs,exercises}/ and tests/unit/test_mgl_corpus.cpp (FR-001)

## Phase 2: Foundational

- [X] T002 Write failing tests in tests/unit/test_mgl_corpus.cpp: manifest schema ("version" 1, provenance, entries with file, kind song|exercise, family, purpose, seed, midi_sha256 of 64 hex), every *.mgl listed exactly once and every entry present, counts (≥ 8 songs in ≥ 8 families, ≥ 12 exercises), zero errors/warnings, canonical form, songs 285..315 s, exercises ≤ 8 bars, compile twice identical and equal to the pin, originality guards (unique titles, deny list, no strings but titles, no comments, unique theme identities vs corpus and existing fixtures); CTest cli.mgl_corpus_* in tests/CMakeLists.txt; MG-165 step in tests/core_standalone/mgl_check.cpp; record the red build/run to .autonomy/evidence/MG-165/red-phase-build.log (FR-002..FR-005)

## Phase 3: User Story 1 - Songs (P1)

- [X] T003 [US1] Write 9 original five-minute song plans (pop, rock, house, lofi, jazz, ambient, folk, cinematic, latin) in tests/fixtures/mgl/corpus/songs/ in canonical form (FR-001, FR-002)

## Phase 4: User Story 2 - Exercises (P1)

- [X] T004 [US2] Write 12 original exercises (scale theme, chord loop, cadences, modulation, tuplets, meter change, pickup, phrase track, density, Euclidean drums, walking bass, counterpoint) in tests/fixtures/mgl/corpus/exercises/ (FR-001, FR-002)

## Phase 5: User Story 3 - Manifest and provenance (P1)

- [X] T005 [US3] Write tests/fixtures/mgl/corpus/corpus.json with provenance and per-plan seeds and SMF pins recorded from the compiler (FR-003, FR-004)

## Phase 6: Polish

- [X] T006 [P] Append §9.14 (corpus, pins, provenance; no syntax change) to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md
- [X] T007 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-165/ (SC-004)

## Dependencies

T001 → T002 (red) → T003-T004 → T005 (pins need the plans) → T006 → T007.

## Parallel Examples

T003 and T004 touch different directories; T006 is independent.

## Implementation Strategy

MVP = songs + manifest; exercises complete the learning set.
