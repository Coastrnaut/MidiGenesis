# Tasks: Whole-song key metamorphic suite (MG-2683)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/song-suite.md, quickstart.md
**Tests**: the feature is a test suite; its planted faults are its own tests.

## Phase 1: Setup

- [X] T001 Register `core.r6_mt_song` (program r6_mt_song_check, mg_core only) next to core.r6_mt_export in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Write the paired fixtures (schema `midigenesis.r6.metamorphic_song_pairs.v1`; "key_b.tonic = key_a.tonic + shift mod 12", same scale, shift -6..6 non-zero; at least four pairs, two with a guitar track, both directions) in tests/r6/metamorphic/song/pairs.json
- [X] T003 Read and validate the pairs (`pairs.bad_json`, `pairs.bad_key`, `pairs.empty`) and compose both songs per pair with composeSong in tests/r6/metamorphic/song/song_check.cpp

## Phase 3: User Story 1 - A whole song in two keys (P1)

**Independent test**: `core.r6_mt_song` passes against the committed verdicts.json.

- [X] T004 [US1] Record `song_transpose_equivariant` per pitched track and `drums_fixed_across_keys` per drum track, tracks matched by name, missing tracks as failures, in tests/r6/metamorphic/song/song_check.cpp
- [X] T005 [US1] Add the declared song exemption table with bounds `octave_fold` and `in_moved_key`, the exemption JSON on failing rows and the audit (unexplained, stale, unknown, bound violation) in tests/r6/metamorphic/song/song_check.cpp
- [X] T006 [US1] Write the verdict record with `--write` and compare it in check mode in tests/r6/metamorphic/song/verdicts.json

## Phase 4: User Story 2 - Guitar in range in both keys (P1)

- [X] T007 [US2] Record `guitar_range_both_keys` ([40, 76], key A and key B) for every Guitar track and fail the audit on any row that does not hold, in tests/r6/metamorphic/song/song_check.cpp

## Phase 5: User Story 3 - The matrix is whole (P2)

- [X] T008 [US3] Check the row count against the composed tracks and add the six planted faults of the contract plus the bound self-tests in tests/r6/metamorphic/song/song_check.cpp

## Phase 6: Polish

- [X] T009 Build mg_core_tests and run `ctest -R "^core\.r6_mt_(song|engines|analyzers|export)$"`; confirm no existing verdicts.json or golden changed (git diff --stat tests/ shows only the new folder and the registration)
- [X] T010 Add `core.r6_mt_song` to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the gate's core filter drops it, and record the measured matrix in research.md

## Dependencies

T001-T003 before every story; US1 before US3 (the audit is reused); US2 independent of US1 after T003.

## Parallel opportunities

None worth splitting: every task edits song_check.cpp.

## Implementation strategy

MVP is US1 (the matrix with its audit); US2 and US3 add the guitar relation and the completeness checks.

## Implementation notes (2026-12-21)

- `ctest -R "^core\.r6_mt_(song|engines|analyzers|export)$"`: 4 of 4 pass. `core.r6_mt_song`: 29 verdicts (18 fails with a
  declared exemption whose bound holds, 11 holds); every planted fault refused.
- No existing verdicts.json, golden or generated song changed; only tests/r6/metamorphic/song/ and the registration are new.
- T010: the MG-715 suites are not in core-step-dropped-tests.tsv (the core filter keeps core.* tests), so no row is added.
