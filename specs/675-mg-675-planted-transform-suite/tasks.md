# Tasks: Planted-transform suite (MG-675, R6-018)

**Input**: spec.md, plan.md, contracts/planted-labels.md, data-model.md, research.md, quickstart.md
**Named test**: `core.r6_transform_suite` (test-first: registered and failing before the library exists)

## Phase 1: Setup

- [X] T001 Merge main into the slot branch and commit the merge before any build (slot feat/mg-675-planted-transforms)
- [X] T002 Register `core.r6_transform_suite` (runner mg_core_tests, program r6_transform_suite_check, args `${MG_FIXTURE_DIR}` and `${PROJECT_SOURCE_DIR}/tests/r6/transforms/labels`, pass regex `r6_transform_suite_check: OK`) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Declare the public API (PlantTransform, names, schema ids, kTransformSuiteVersion = 1, kPlantLevels = 4, PlantRequest, PlantResult, plantTransform, verifyPlanting, compositionSha256) in include/midigenesis/analysis/transform_suite.h with red-phase stubs returning `transform.unimplemented` in src/analysis/transform_suite.cpp

## Phase 3: User Story 1 - Plant with ground-truth labels (P1)

Goal: every (song, transform, level, seed) gives an output song and a label listing every planted occurrence and change.
Independent test: 672 plantings on the 24 frozen songs each have exactly one occurrence whose notes match the output.

- [X] T004 [US1] Write the test cases in tests/core_standalone/r6_transform_suite_check.cpp: compile the 24 songs of tests/fixtures/r6/main/songs with seed 20261203, read the frozen seeds of tests/fixtures/r6/main/planted-transform-seeds.json, plant all 7 transforms x levels 1..4, require one occurrence per label whose notes equal the output's target-track notes inside the window, and the refusal cases `transform.unknown`, `transform.bad_level` (levels 0 and 5), `transform.no_inner_voice` (song with two pitched tracks), `transform.no_source` (top voice with fewer than 3 notes per bar), `transform.no_target` (one-bar song), and the lock rule (FR-011: with the top-voice track locked every planting refuses with `transform.no_target`; with one locked note the planted window never covers it); build and see it fail on the stubs
- [X] T005 [US1] Implement voice selection, source passage choice and the target window search (non-overlap, song end, MIDI range, locks per FR-011, chords for reharmonise) in src/analysis/transform_suite.cpp
- [X] T006 [US1] Implement the seven transforms with the frozen grid of plan.md (transpose ±2/4/5/7; re_rhythm 1/4..4/4 of IOIs from {ppq/2, ppq, 3ppq/2, 2ppq}; ornament 1..4 graces +2 semitones ppq/4; inner_voice velocity offset 0/-10/-20/-30 with octave shift; reharmonise root shift 9/4/5/6 with chord split and accompaniment moves; fragment keep 3/4, 2/3, 1/2, 1/3 (at least 2); augment 3/2, 2, 5/2, 3) in src/analysis/transform_suite.cpp
- [X] T007 [US1] Apply the planting (remove overlapping target notes, add planted notes with empty motif id, replace chords, move accompaniment) and build the label document per contracts/planted-labels.md in src/analysis/transform_suite.cpp

## Phase 4: User Story 2 - Deterministic, reproducible planted sets (P1)

Goal: byte-identical reruns and committed golden files.
Independent test: each planting twice gives identical bytes; regenerated set equals tests/r6/transforms/labels/*.json.

- [X] T008 [US2] Add to tests/core_standalone/r6_transform_suite_check.cpp: plant every case twice and compare output JSON and label bytes; seed-use check (another seed changes source or target on at least one song); `--write` mode writing tests/r6/transforms/labels/main-NN.json (schema midigenesis.r6.planted_set.v1) and the default compare mode failing on any byte difference; `--midi-out DIR` option
- [X] T009 [US2] Generate and commit the 24 golden files tests/r6/transforms/labels/main-01.json .. main-24.json and tests/r6/transforms/README.md (what, schema link, regeneration command, generator version rule)

## Phase 5: User Story 3 - Disagreement is detected (P1)

Goal: verifier reports every disagreement kind.
Independent test: own labels verify clean; each corruption is reported.

- [X] T010 [US3] Add to tests/core_standalone/r6_transform_suite_check.cpp: verifier clean on all 672 plantings; corruptions reported for every transform: planted note pitch changed, start changed, track changed in the label; unlabelled note added to the output; params changed so the relation breaks
- [X] T011 [US3] Implement verifyPlanting (hash checks, reconstruction from input + changes + occurrences, source presence, independent per-transform relation check) in src/analysis/transform_suite.cpp

## Phase 6: Polish

- [X] T012 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_transform_suite)"` gives Total Tests: 1
- [X] T013 Run the named test in Release (build token, below normal, -j 8, --timeout 900) and the governance/docs suite `ctest --preset windows-msvc-release -R "^(governance|docs)\."`
- [X] T014 Core-release build and tests are left to the lead gate and CI (CLAUDE.md B6: agents never build windows-msvc-core*); the Qt-free boundary is covered by `governance.qt_free_core` and the mg_core link check in the Release suite
- [X] T015 Merge main, run the full Release ctest through the build token, write evidence under .autonomy/evidence/MG-675/ (command, exit code, log sha256, revision)
- [X] T016 Checklist count 0 (`grep -c "\- \[ \]" specs/675-mg-675-planted-transform-suite/checklists/*.md`), send the contract path to the research session, final report

## Dependencies

T001-T002 -> T003 -> T004 -> T005-T007 -> T008-T009 -> T010-T011 -> T012-T016. All stories share one source file and one
test file, so no [P] tasks. US2 and US3 depend on US1's planting.

## Implementation strategy

MVP = US1 (labels). US2 adds goldens, US3 the verifier; all three are required for the ledger acceptance.

## Phase 7: Convergence

- [X] T017 Document the transpose direction fallback (seed-chosen direction, the other direction when a pitch would leave 0..127) in specs/675-mg-675-planted-transform-suite/contracts/planted-labels.md per FR-009 (partial)
