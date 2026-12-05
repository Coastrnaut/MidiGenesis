# Tasks: Metamorphic relation library (MG-707, R6-136)

**Input**: Design documents from `specs/707-mg-707-metamorphic-relation-library/` (spec.md, plan.md, research.md,
data-model.md, contracts/metamorphic-relations-api.md, quickstart.md)

**Tests**: required (constitution V, preamble S5). Named tests: `core.r6_metamorphic_transforms` (US1) and
`core.r6_metamorphic_inverse` (US2). Each test task is written before the implementation it guards and fails
without it (it does not link or reports failures against a stub).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Configure the slot (`cmake --preset windows-msvc`) and confirm the Release tree builds before changes
- [X] T002 [P] Write the constructed engine-free MGL fixtures, each with a provenance header (written for the project, no copied music): `tests/r6/metamorphic/fixtures/accidentals.mgl` (sharps, flats, naturals at octave edges B/C/E/F, double accidentals, slash chords, patches, registers, interval motif), `tests/r6/metamorphic/fixtures/tempo_map.mgl` (TEMPO 100 plus a later tempo change, 3/4 then 4/4 meter change, several sections), `tests/r6/metamorphic/fixtures/drums_channels.mgl` (drum track on channel 10 written with PATCH notes, pitched tracks on explicit channels), `tests/r6/metamorphic/fixtures/sections.mgl` (five sections with section-specific themes)

## Phase 2: Foundational (blocking)

- [X] T003 Declare the API in `include/midigenesis/analysis/metamorphic_relations.h` per contracts/metamorphic-relations-api.md: `ExpectationKind` (`invariant | equivariant | known-change | undeclared`), 15 `ComponentClass` values, 17 `ScoreComponent` values, `RelationInfo`, `CaseOutcome` (`applied | identity | inapplicable`), `CaseResult<T>`, `Violation`, `RelationParams`, `ShiftUnit`, `RespellMode`, every transform, `checkDeclared`, `checkDeclaredDocument`, `smfBytes`, `invertPermutation` (Qt-free includes only)
- [X] T004 Register both tests in `tests/core/CMakeLists.txt` (append; `mg_test_program(mg_core_tests r6_metamorphic_transforms_check r6/metamorphic/transforms_check.cpp)` and `r6_metamorphic_inverse_check`, link mg_core, PASS_REGULAR_EXPRESSION `..._check: OK`, args: R6-004 songs dir `${MG_FIXTURE_DIR}/r6/main/songs` and `${CMAKE_CURRENT_SOURCE_DIR}/r6/metamorphic/fixtures`), then re-run `cmake --preset windows-msvc`

## Phase 3: User Story 1 - Named transforms with declared expectations (P1) MVP

**Goal**: one catalogue of seven relations; each transform changes exactly its footprint as declared.
**Independent test**: `core.r6_metamorphic_transforms`.

- [X] T005 [US1] Write `tests/r6/metamorphic/transforms_check.cpp` first: (a) catalogue has exactly the 7 names in order, unique, every class present once per expectation set (time_shift: bars and ticks sets), parameter range and footprint non-empty (US1-AS1, SC-001); (b) every transform on in-test scores, the four fixtures and the 24 R6-004 songs gives 0 `checkDeclared` violations and the declared map holds (US1-AS2, US1-AS5); (c) channel remap: all 14 rotations and swap 0<->1 keep channel-9 tracks on 9 and move no track onto 9; a permutation with p[9] != 9 fails `mr.bad_parameter` (US1-AS3, SC-003); (d) transposition +11 on a score with pitch 120 is `inapplicable` `transpose.out_of_range` and the returned score equals the input (no clamping) (US1-AS4); (e) planted faults detected by `checkDeclared`: velocity changed under transpose, drum notes transposed, wrong amount (+k+1) (US1-AS6, SC-005 part); (f) respelling (`black_keys` and `full`) changes at least one name in `accidentals.mgl`, `checkDeclaredDocument` passes, and the compiled SMF is byte-identical for every engine-free fixture; R6-004 song results printed (US2-AS3 cross-check); (g) determinism: every transform applied twice to the same input gives byte-identical `smfBytes` and equal results (FR-013); prints `r6_metamorphic_transforms_check: OK`
- [X] T006 [US1] Implement the catalogue, names and expectation tables (plan §Component classes table, verbatim) in `src/analysis/metamorphic_relations.cpp`
- [X] T007 [US1] Implement `transpose` (pitched tracks only, chords root/pcs/bass +k mod 12 with symbol re-spelled via `theory::keyPrefersFlats`, key and key changes; `transpose.out_of_range` without clamping; `mr.bad_parameter` unless 1<=|k|<=11) in `src/analysis/metamorphic_relations.cpp`
- [X] T008 [US1] Implement `scaleTempo` (factors 1/2, 3/4, 3/2, 2 and inverses 2/3, 4/3; `round(m/s)`; `tempo_scale.not_invertible` when `round(round(m/s)*s) != m`; `tempo_scale.out_of_range` outside 1..0xFFFFFF) in `src/analysis/metamorphic_relations.cpp`
- [X] T009 [US1] Implement `shiftTime` (Bars: insert/remove bars at the start, tick-0 tempo and bar-0 meter kept, later maps moved, removal only of empty bars else `time_shift.before_start`; Ticks: 0<|d|<ticksPerBeat(0), events only, `time_shift.before_start`) in `src/analysis/metamorphic_relations.cpp`
- [X] T010 [US1] Implement `reorderTracks`, `remapChannels` (p[9]==9 else `mr.bad_parameter` `channel_remap.drum_channel`), `invertPermutation` and permutation validation in `src/analysis/metamorphic_relations.cpp`
- [X] T011 [US1] Implement `respellComposition` (identity), `respellDocument` (`black_keys`, `full`; themes, interval start, transform axes, patch pitches, registers, absolute chord roots and slash basses incl. repeat groups; KEY, modulations, romans untouched; unchanged names counted) and `reorderSections` (p[0]==0 else `section_reorder.first_fixed`) in `src/analysis/metamorphic_relations.cpp`
- [X] T012 [US1] Implement `checkDeclared` (17 score components, tracks aligned by unique stable id, footprint violations plus declared-map checks per relation) and `checkDeclaredDocument` (respell: documents equal after mapping names to MIDI numbers and chords to parsed root/quality/bass; section reorder: permuted sections, every other statement equal) and `smfBytes` in `src/analysis/metamorphic_relations.cpp`
- [X] T013 [US1] Build Release (below-normal, -j 8) and run `ctest --preset windows-msvc-release -R "^core\.r6_metamorphic_transforms$"` until it passes; commit WIP

## Phase 4: User Story 2 - Inverse round trip to the same SMF (P1)

**Goal**: every relation round-trips to byte-identical SMF on all applicable cases.
**Independent test**: `core.r6_metamorphic_inverse`.

- [X] T014 [US2] Write `tests/r6/metamorphic/inverse_check.cpp` first: for the 24 R6-004 songs, the four fixtures and the in-test scores, every relation and grid value (transpose +/-1..11; tempo 0.5, 0.75, 1.5, 2; time shift bars 1, 2, 4 and ticks ppq/4, ppq/2, ppq/3 when integral, each positive and negative; track rotations and reversal; channel rotations 1..14 and swap; respell both modes; section rotations and reversal): forward then inverse, compare `smfBytes` with the original (MGL relations: `sameAst` and the compiled SMF) (US2-AS1, US2-AS3, US2-AS4); count applied/identity/inapplicable per relation and grid value with reasons and print them (US2-AS2); fail if any relation/grid value has 0 applied cases (FR-011); planted broken inverse (transpose +k then -(k-1)) reported with relation, parameter and song (US2-AS5); prints `r6_metamorphic_inverse_check: OK`
- [X] T015 [US2] Fix any round-trip failure found by T014 in `src/analysis/metamorphic_relations.cpp` (never by weakening the test); rebuild and run `ctest --preset windows-msvc-release -R "^core\.r6_metamorphic_inverse$"` until it passes; commit WIP

## Phase 5: Polish and cross-cutting

- [X] T016 Update `docs/lab/engineering/rounds/round6/contracts/metamorphic-relations.md` if implementation details changed (reason codes, grids, observed coverage summary)
- [ ] T017 `git merge main` (commit at once), configure, Release build, test-count check `ctest --preset windows-msvc-release -N -R "^(core\.r6_metamorphic_transforms|core\.r6_metamorphic_inverse)"` = Total Tests: 2, run the named tests, run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` and the full Release ctest (`-j 8 --timeout 900`, below-normal); core-release build/tests skipped (B6, gate covers)
- [ ] T018 Write evidence under `.autonomy/evidence/MG-707/<utc>/` (commands, exit codes, log sha256, revision; no user paths) for both named tests and the count check
- [ ] T019 Confirm `grep -c "\- \[ \]" specs/707-mg-707-metamorphic-relation-library/checklists/*.md` prints 0 for each file; final commit; P9 report

## Dependencies

- T001 -> T003 -> T004 -> US1 (T005 before T006..T012, then T013) -> US2 (T014 then T015) -> Polish.
- T002 [P] runs alongside T003 (different files). US2 reuses the US1 transforms; its test can be written in parallel
  with US1 implementation (different file) but passes only after T012.

## Parallel example

- T002 (fixtures) with T003 (header); T014 (inverse test source) with T006..T012 (library source).

## Implementation strategy

MVP = US1 (catalogue + transforms + declared-change check, `core.r6_metamorphic_transforms`); then US2 adds the full
round-trip sweep. Commit WIP after each phase.

## Phase 6: Convergence

- [ ] T020 Document the public helpers `respellPitchName`, `respellChordSymbol`, `changedComponents` and `outcomeName` and the `std::string_view` relation parameter in specs/707-mg-707-metamorphic-relation-library/contracts/metamorphic-relations-api.md per plan: Interfaces (unrequested)
