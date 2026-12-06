# Tasks: Near-duplicate representations in the shared detector library (MG-743, R6-219)

**Input**: specs/743-mg-743-near-duplicate-representations-in-the-shared-det/ (spec.md, plan.md, research.md,
data-model.md, contracts/similarity-representations.md, quickstart.md)

**Tests**: required (test-first). Named tests: `core.r6_simrepr_invariance`, `core.r6_simrepr_containment`,
`core.r6_simrepr_deterministic`. Each test task is written and seen failing (or not compiling against the header stub)
before the implementation it guards.

## Phase 1: Setup

- [ ] T001 Create the test directory tests/r6/autonomy/similarity_repr/ with README.md (what each check proves, how to regenerate goldens with `--write`, fixtures: tests/fixtures/r6/main/songs and tests/r6/transforms/labels)
- [ ] T002 Register `core.r6_simrepr_invariance`, `core.r6_simrepr_containment`, `core.r6_simrepr_deterministic` in tests/core/CMakeLists.txt (mg_core_tests runner, link mg_core only, PASS_REGULAR_EXPRESSION `<program>: OK`, every preset)

## Phase 2: Foundational

- [ ] T003 Write the header include/midigenesis/analysis/similarity_representations.h per contracts/similarity-representations.md: enum `SimRepr` (interval, contour, onset), names and `simReprFromName`, defaults (6 steps, 6 steps, 2 bars), ranges ("n 2..16 for steps, 1..8 for bars"), `ReprSelection` (track -1 = every pitched track, half-open span, voices all|top), `ReprSet`, `ReprComparison`, `representation()`, `compareRepresentations()`, `reprSetJson()`, `reprComparisonJson()`, version `mg-743/1`
- [ ] T004 Write the MG-270 golden first: in tests/r6/autonomy/similarity_repr/simrepr_deterministic_check.cpp serialise `analyzeBatchDiversity` for main-01..main-06 (voices top and all) and write tests/r6/autonomy/similarity_repr/golden/diversity-mg270.json with the build that has no MG-743 implementation (diversity.cpp untouched)

## Phase 3: User Story 1 - invariance (P1)

**Goal**: a planted copy reaches resemblance 1.0 in the representation invariant to its transform. **Independent test**: `core.r6_simrepr_invariance`.

- [ ] T005 [US1] Write tests/r6/autonomy/similarity_repr/simrepr_invariance_check.cpp: compile the 24 songs (seed 20261203), re-plant transpose L1-4, re_rhythm L4, inner_voice L1-4, augment L1-4 with the golden label seeds (output hash equal to the golden label), build source and occurrence passages from label notes on the song's time map, check the contract table for every known comparison, require >= 10 known comparisons per transform and representation, inner-voice contrast (all-voices interval containment 1.0, top-voice containment < 1.0 in the host window), negative: a too-short passage gives known false
- [ ] T006 [US1] Implement voice-line selection, the `interval` and `contour` n-gram sets and `onset` shingles in src/analysis/similarity_representations.cpp (lines from `voiceLines()`, drums/percussion excluded, span filter by onset, MG-270 rhythm class, offsets scaled to 480 per quarter, width from `ticksPerBar` at the anchor's bar)
- [ ] T007 [US1] Implement `compareRepresentations` (exact resemblance and both containments, known false on an empty set, `simrepr.mismatch`) and validation (`simrepr.bad_n`, `simrepr.bad_track`, `simrepr.bad_span`) in src/analysis/similarity_representations.cpp
- [ ] T008 [US1] Build and run `core.r6_simrepr_invariance` until it passes; record the printed counts

## Phase 4: User Story 2 - containment (P1)

**Goal**: a transplanted section's containment equals its share. **Independent test**: `core.r6_simrepr_containment`.

- [ ] T009 [US2] Write tests/r6/autonomy/similarity_repr/simrepr_containment_check.cpp: seeded integer-walk hosts A1 + S + A2 at bar lines (one pitched track, varying IOIs), S standalone; Scenario 2.1 (interval, contour: containment of S in H = 1.0 and |containment of H in S - share| <= 1 / |G(H)|, share = windows wholly in S / host windows), 2.2 (H restricted to the span of S: resemblance 1.0 in all three), 2.3 (host without S: containment < 1.0); error codes `simrepr.mismatch`, `simrepr.bad_n`, `simrepr.bad_track`, `simrepr.bad_span`
- [ ] T010 [US2] Run `core.r6_simrepr_containment` until it passes (fix src/analysis/similarity_representations.cpp if needed)

## Phase 5: User Story 3 - determinism and unchanged results (P2)

**Goal**: byte-identical, named results; MG-270 unchanged. **Independent test**: `core.r6_simrepr_deterministic`.

- [ ] T011 [US3] Extend tests/r6/autonomy/similarity_repr/simrepr_deterministic_check.cpp: whole-song sets of the 24 songs in three representations plus pairwise comparisons of main-01..main-04, produced twice (byte-identical) and compared with tests/r6/autonomy/similarity_repr/golden/simrepr-songs.json; every JSON names representation, n, unit and version `mg-743/1`; MG-270 golden compared byte for byte
- [ ] T012 [US3] Write tests/r6/autonomy/similarity_repr/golden/simrepr-songs.json with `--write` once T006-T007 are done; run `core.r6_simrepr_deterministic` until it passes

## Phase 6: Polish

- [ ] T013 Test-count check: `ctest --preset agent-ninja-release -N -R "^core\.r6_simrepr_(invariance|containment|deterministic)$"` reports Total Tests: 3
- [ ] T014 Run the three named tests in Release (and the analysis neighbours `core.r6_all_voices_fingerprint`, `core.r6_inner_voice_motif`, `core.r6_screen`); the core-release build is run by the lead's gate (B6)
- [ ] T015 Write evidence under .autonomy/evidence/MG-743/ (command, exit code, log sha256, revision)
- [ ] T016 Checklist count 0: `grep -c "\- \[ \]" specs/743-mg-743-near-duplicate-representations-in-the-shared-det/checklists/*.md`; final report (P9)

## Dependencies

- T001-T002 -> T003 -> T004 (golden before implementation) -> US1 (T005-T008) -> US2 (T009-T010) -> US3 (T011-T012) -> Polish.
- US2 and US3 test files are independent of US1's test file ([P] possible for writing T009 and T011 after T003).

## Parallel example

- After T003: T005, T009 and T011 are on different files and can be written in parallel; implementation T006-T007 is one file.

## Implementation strategy

MVP = US1 (invariance); then containment and determinism. One commit per phase.
