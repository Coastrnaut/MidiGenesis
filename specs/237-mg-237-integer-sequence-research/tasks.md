# Tasks: MG-237 Integer sequence research

**Input**: `specs/237-mg-237-integer-sequence-research/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-237`) and create `specs/237-mg-237-integer-sequence-research/`

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_integer_sequences.cpp`: hand-written prefixes (A001223, A001462, van der Corput base 2 plus 5 -> 7/9 in base 3, A001951, A000201, A002487, A020985) and independent constructions (trial division, self-describing Golomb, floating radical inverse, long-double Beatty, memoised Stern, Rudin-Shapiro recursion; Rayleigh partition for phi) (FR-001, SC-001)
- [X] T003 Add five contexts (D minor 4/4 60-91, E major 3/4, D minor 6/8, a 12-semitone register 60-72, G major without harmony), generic checks (span, register, bar / lcm(60, N) lattice, velocity, distinct pitch per onset) (FR-008), six mapping properties with searches over the seeded ranges ("prime start < 32; Golomb n0 in 1..16; vdC base in {2, 3}, rate r in {1, 2}; Beatty alpha in {sqrt 2, phi}; Stern-Brocot start in the cyclic list of pairs with terms <= 6; Rudin-Shapiro n0 < 64"), 6 x 5 seeds x 5 contexts with >= 2 distinct outputs, and the matrix against the other strategies and `prime_degrees`, `golomb_durations`, `van_der_corput_melody`, `stern_diatomic_melody`, `rudin_shapiro_accents`, `polyrhythm_layers`, `hocket` (FR-002..FR-007, FR-010, SC-002) in `tests/unit/test_integer_sequences.cpp`
- [X] T004 Add registry contracts (category `sequence`, role Lead, provenance "no OEIS data bundled"), typed errors (1 bar, span 11, unknown id) (FR-009), locked chords read only and baseline fingerprints (FR-011) in `tests/unit/test_integer_sequences.cpp`
- [X] T005 Build and record the failing build in `.autonomy/evidence/MG-237/red-phase-build.log` (exit code included)
- [X] T006 Declare constants, the six sequence functions, `integerSequenceStrategy`, `registerIntegerSequenceStrategies` in `include/midigenesis/generators/integer_sequences.h` per contracts/integer-sequences-api.md

## Phase 3: User Story 1 - Trustworthy sequences (P1)

- [X] T007 [US1] Implement the six sequences from their definitions with exact integer arithmetic in `src/generators/integer_sequences.cpp` (FR-001)

## Phase 4: User Story 2 - Bounded mappings (P1)

- [X] T008 [US2] Implement grid, zones, validation and `is_prime_gap_rhythm`, `is_golomb_staircase`, `is_vdc_fill` in `src/generators/integer_sequences.cpp` (FR-002..FR-004, FR-008, FR-009)
- [X] T009 [US2] Implement `is_beatty_hocket`, `is_stern_brocot_polyrhythm`, `is_rudin_shapiro_walk` in `src/generators/integer_sequences.cpp` (FR-005..FR-007)

## Phase 5: User Story 3 - Licence and history (P1)

- [X] T010 [US3] Append `intseq::registerIntegerSequenceStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `226 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-011)
- [X] T011 [US3] Verify the `docs/catalog/fixtures.json` diff only adds `is_*` entries and the count line, and that no OEIS data file is added to the repository (SC-003, FR-011)

## Phase 6: Polish and evidence

- [X] T012 Debug/Release/core gates with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-237/`
- [X] T013 Commit `feat(mg-237): ...` (no attribution lines)

## Dependencies

Serial T001 -> T013; T002-T005 before T006-T009; T010 after all strategies.

## Parallel opportunities

None worth splitting (one module, one test file).

## Implementation strategy

MVP = sequences + reference tests, then mappings, then integration and gates.

## Phase 7: Convergence

- [X] T014 Add a context with a diminished triad (vii°) in a 12-semitone register and assert all six strategies succeed with the generic rules in `tests/unit/test_integer_sequences.cpp` per Edge Cases (zone fallback) (partial)
- [X] T015 Assert at most two notes per onset in the generic rules in `tests/unit/test_integer_sequences.cpp` per FR-008 (partial)
