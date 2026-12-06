# Tasks: Album sequencing with relation objectives and exact permutation baseline (MG-765, R6-101)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/album-sequence.md, quickstart.md
**Tests**: test-first; named tests `core.r6_album_sequence`, `core.r6_album_sequence_exact_null`, `cli.r6_album_sequence`.
**Gate**: implementation starts only after MG-759 is on main (`git log main --grep MG-759`); merge main first.

## Phase 1: Setup

- [X] T001 Merge main (with MG-759) into the group branch and re-run `cmake --preset windows-msvc-ninja`
- [X] T002 Create tests/r6/autonomy/album_sequence/README.md naming the three tests, the constructed albums with known best orders and the frozen-song baselines
- [X] T003 Declare the API in include/midigenesis/analysis/album_sequence.h (SeqTrack {id, song, energy}, ProfileScorer, SeqOptions {seed 20261203, samples 100000, exactLimit 8}, SeqObjective, SeqReport, albumSequence, albumSequenceJson, schema `mg.album.sequence/1`) with a stub in src/analysis/album_sequence.cpp

## Phase 2: Foundational

- [X] T004 Write tests/r6/autonomy/album_sequence/album_sequence_fixture.h: short synthetic songs with one key, one tempo and a few bars (scale melodies plus a chord track), and relation plans built in code (mg.album.relations/1 steps)
- [X] T005 Register `core.r6_album_sequence` and `core.r6_album_sequence_exact_null` in tests/core/CMakeLists.txt (mg_core_tests programs, PASS_REGULAR_EXPRESSION "<program>: OK", TIMEOUT 600)

## Phase 3: User Story 1 - choose the best order (P1)

**Independent test**: `core.r6_album_sequence`

- [X] T006 [US1] Write the failing test tests/r6/autonomy/album_sequence/album_sequence_check.cpp: 5 songs in C, G, D, A, E (shuffled input) with dominant declared at every step -> chosen order C G D A E with 0 violations; tempo-band case with one feasible order; two relation-feasible orders that differ in seam distance -> the smaller; a full tie -> the input order; profile rise-v1 with all-free plan and planned energies -> the rising order; profile none -> energies change nothing (SC-004); 8 tracks in under 30 s (SC-005)
- [X] T007 [US1] Implement step cost tables (measurePair/measureSeam cached by declaration and ordered pair; violations = key fail + tempo fail + seam fails; seam distance in band widths; unknown values add nothing), the lexicographic objective and the exhaustive search with first-best tie-break in src/analysis/album_sequence.cpp
- [X] T008 [US1] Implement the profile term through the ProfileScorer (0 for none) and the plan-length fallback to the all-free default (`plan_source: default` with reason) in src/analysis/album_sequence.cpp

## Phase 4: User Story 2 - permutation baseline (P1)

**Independent test**: `core.r6_album_sequence_exact_null`

- [X] T009 [US2] Write the failing test tests/r6/autonomy/album_sequence/album_sequence_null_check.cpp: 6 frozen R6-004 songs -> method exhaustive, 720 orders, distribution sums to 720, percentiles of chosen and current in [0, 100], identical on rerun; 9 tracks -> method sampled, 100,000 orders, seed 20261203, identical on rerun; 1 track -> percentile null and the nothing-to-order statement
- [X] T010 [US2] Implement the percentile (100 x (worse + equal/2) / orders on (violations, seam distance)), the distribution, the seeded sampling (RandomStream(seed).substream("album-sequence"), Fisher-Yates, current order added) and the curves (energy, tempo, density, register) plus albumSequenceJson in src/analysis/album_sequence.cpp

## Phase 5: User Story 3 - studio CLI (P1)

**Independent test**: `cli.r6_album_sequence`

- [X] T011 [US3] Write the failing CLI test tests/r6/autonomy/album_sequence/r6_album_sequence.cmake (fixture albums with song versions and a relation plan -> outcome sequenced with chosen and current order, percentiles, method, curves, album unchanged; one song -> nothing_to_order; no album -> ws.album.none exit 7; unknown profile -> ws.album.order_profile exit 5; unknown token -> ws.album.token exit 2; Qt-free host refused; rerun byte-identical) and register `cli.r6_album_sequence` in tests/cli/CMakeLists.txt (only with midigenesis_ws)
- [X] T012 [US3] Implement the handler and catalogue row (`album sequence`, params {order_profile, album, seed}, outcomes sequenced|nothing_to_order, side effect read, codes {0,1,2,3,4,5,7}, output schema in the catalogue subset) in src/cli/studio_album_sequence.cpp; option mapping for --seed if absent in src/cli/studio_core.cpp; declare in src/cli/studio_core.h and register in src/cli/studio_commands.cpp

## Phase 6: Polish

- [X] T013 Regenerate docs/lab/reference/cli/command-catalog.md and the studio action audit; honesty-reasons entry for r6_album_sequence.cmake; pins-manifest entries as goldens_update requires
- [X] T014 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_album_sequence|core\.r6_album_sequence_exact_null|cli\.r6_album_sequence)$"` gives 3; run them green (core-release build and tests run in the lead's gate)
- [X] T015 Evidence under .autonomy/evidence/MG-765/ (command, exit code, log sha256, revision); checklist count 0; final report

## Dependencies

T001 (MG-759 on main) -> all; T003 -> T006, T009; US1 before US2 (same source file); T012 after T007-T010; Polish last.

## Parallel examples

T002 and T004; T009 written while T007 is implemented; T011 alongside T010.

## Implementation strategy

MVP = US1 (exhaustive best order); then the baseline (US2); then the CLI (US3).

## Phase 7: Convergence

- [ ] T016 Add an `arch-v1` order-profile case with a known best order (all-free plan) to tests/r6/autonomy/album_sequence/album_sequence_check.cpp per US1/AC5 (partial)
- [ ] T017 Cover `--seed N` in tests/r6/autonomy/album_sequence/r6_album_sequence.cmake or record why the CLI case is omitted, per FR-006 (partial)
