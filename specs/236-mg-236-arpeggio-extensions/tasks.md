# Tasks: MG-236 Arpeggio extensions

**Input**: `specs/236-mg-236-arpeggio-extensions/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-236`) and create `specs/236-mg-236-arpeggio-extensions/`

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_arpeggio_extensions.cpp`: five contexts (D minor 4/4 55-91, E major 3/4, D minor 6/8, a 24-semitone register 55-79, G major without harmony), independent step/ladder/register helpers ("Ladder: sorted chord tones in [low, low + 23]"), generic checks (span, register, step grid, velocity, distinct pitch per onset) (FR-001), registry contracts (category `arpeggio`, role Arpeggio), typed errors (1 bar, span 23, unknown id) (FR-009), locked chords read only, baseline fingerprints (FR-010)
- [X] T003 Add six order/duration properties (FR-002..FR-007), 6 x 5 seeds x 5 contexts with >= 2 distinct outputs (SC-001), and the matrix against the other strategies and all eight `arp_*` (FR-008) in `tests/unit/test_arpeggio_extensions.cpp`
- [X] T004 Add the order-aware descriptor (signed interval classes, direction runs, inter-onset steps, notes per onset; blocks normalised) and the cosine < 0.98 separation on the catalog fixture (FR-008, SC-002) in `tests/unit/test_arpeggio_extensions.cpp`
- [X] T005 Build and record the failing build in `.autonomy/evidence/MG-236/red-phase-build.log` (exit code included)
- [X] T006 Declare constants, `arpeggioExtension`, `registerArpeggioExtensionStrategies` in `include/midigenesis/generators/arpeggio_extensions.h` per contracts/arpeggio-extensions-api.md
- [X] T007 Implement step grid, ladder/registers, validation and errors in `src/generators/arpeggio_extensions.cpp` (FR-001, FR-009)

## Phase 3: User Story 1 - Distinct arpeggios (P1)

- [X] T008 [US1] Implement `ax_pendulum_skip` and `ax_alternating_inversion` in `src/generators/arpeggio_extensions.cpp` (FR-002, FR-003)
- [X] T009 [US1] Implement `ax_rhythmic_mask` and `ax_register_exchange` in `src/generators/arpeggio_extensions.cpp` (FR-004, FR-005)
- [X] T010 [US1] Implement `ax_interleaved_sets` and `ax_phase_shift` in `src/generators/arpeggio_extensions.cpp` (FR-006, FR-007)

## Phase 4: User Story 2 - Failures and history (P1)

- [X] T011 [US2] Append `arpx::registerArpeggioExtensionStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `220 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-010)
- [X] T012 [US2] Verify the `docs/catalog/fixtures.json` diff only adds `ax_*` entries and the count line (SC-003)

## Phase 5: Polish and evidence

- [X] T013 Debug/Release/core gates with logs, exit codes, test counts, the measured cosine table and notes in `.autonomy/evidence/MG-236/`
- [X] T014 Commit `feat(mg-236): ...` (no attribution lines)

## Dependencies

Serial T001 -> T014; T002-T005 before T006-T010; T011 after all strategies.

## Parallel opportunities

None worth splitting (one module, one test file).

## Implementation strategy

MVP = grid + ladder + pendulum, then the other strategies, then the distinctness evidence, integration and gates.

## Phase 6: Convergence

- [X] T015 Add a seventh-chord progression context and assert the generic rules (span, register, grid, chord tones at onsets, distinct pitches) for all six strategies over 5 seeds in `tests/unit/test_arpeggio_extensions.cpp` per Edge Cases / FR-001 (partial)
