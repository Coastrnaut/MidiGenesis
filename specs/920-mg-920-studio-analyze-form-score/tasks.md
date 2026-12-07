# Tasks: `studio analyze form-score` (MG-920)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/form-score-cli.md, quickstart.md
**Tests**: required by the spec (SC-005: `core.r7_form_score`, `cli.r7_form_score`).

## Phase 1: Setup

- [ ] T001 Create the G4 test registration file tests/r7/analysis_outputs/analysis_outputs.cmake and include it once from tests/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 [P] SMF view with smf.py semantics (chunks, running status, velocity-0 on = off, FIFO pairing, tuple sort, sorted metre set; errors smf.not_smf, smf.truncated) in include/midigenesis/analysis/smf_view.h and src/analysis/smf_view.cpp
- [ ] T003 [P] CPython 3.12 float sum helper in include/midigenesis/analysis/py_sum.h

## Phase 3: User Story 1 - score a realised song (P1)

**Goal**: boundaries, labels and score equal e02 on the same SMF. **Independent test**: `cli.r7_form_score` oracle cases.

- [ ] T004 [US1] Port bar_vectors, segment, canon and form_score (constants 2, 0.0, 2, 0.95; first-maximum and (-novelty, bar) tie rules) to src/analysis/structure_adherence.cpp, declared in include/midigenesis/analysis/structure_adherence.h
- [ ] T005 [US1] Command `analyze form-score` (input read, --target tokens per character / comma / `-`, result mg.form_score/1 with input file name and sha256 only, parameters block, catalog row with exit codes 0 1 2 3 5, closed param schema, output schema, side effect read, base revision none, example) in src/cli/studio_analyze_form_score.cpp; register in src/cli/studio_core.h and src/cli/studio_commands.cpp
- [ ] T006 [US1] Core test on hand-built SMF bytes with hand-computed expectations (two-part, AABA, metre 3/4, running status, velocity-0 off, non-MTrk chunk, unmatched on, ties) in tests/r7/analysis_outputs/form_score_check.cpp registered as core.r7_form_score
- [ ] T007 [US1] Equivalence: realise the 5 genre fixtures (seed 1) with the real `studio snapshot`, write their e02 `flat` rewrites to tests/fixtures/r7/form_score/<name>.flat.mgl, run the unchanged e02 functions on every SMF plus synthetic files and store oracle JSON (with the SMF sha256) in tests/fixtures/r7/form_score/oracle.json; record the per-field comparison and the proposed path-map row in specs/920-mg-920-studio-analyze-form-score/equivalence.md
- [ ] T008 [US1] CLI test: snapshot each fixture and flat ablation, compare SMF sha256 with the oracle (stale-fixture check), run `studio analyze form-score` on midigenesis_ws (twice) and midigenesis_studio_core, compare fields with the oracle, in tests/r7/analysis_outputs/form_score_cli.cmake registered as cli.r7_form_score

## Phase 4: User Story 2 - segmentation without a target (P2)

- [ ] T009 [US2] CLI test cases without --target (score fields null) and with `--target -` (empty order, checks as e02) in tests/r7/analysis_outputs/form_score_cli.cmake

## Phase 5: User Story 3 - refusals (P2)

- [ ] T010 [US3] CLI test cases: no --input (2, studio.usage.input), .mgl input (2, studio.usage.input_format), text file named .mid (5, studio.validation.smf.not_smf), empty comma token (2, studio.usage.target) in tests/r7/analysis_outputs/form_score_cli.cmake

## Phase 6: Polish

- [ ] T011 Regenerate the command catalog, studio action audit and studio client api block with `cmake -DREASON=... -DCLASS=catalogs -P cmake/goldens_update.cmake` (never by hand); docs/lab/reference/cli/command-catalog.md, scripts/experiments/studio.py
- [ ] T012 Confirm scripts/experiments/e02/analysis.py is unchanged in the branch diff (FR-013) and that the command writes nothing and opens no connection (FR-008: no output option, no network code in the command file); then build Release, run `ctest -R "^(core\.r7_form_score|cli\.r7_form_score)$"` and the catalog/docs/governance checks; the full Release ctest runs once for the group after the final `git merge main`

## Requirement coverage

FR-001 T005; FR-002 T004, T006, T007; FR-003 T002, T006; FR-004 T005, T008; FR-005 T009; FR-006 T005, T011; FR-007 T005, T008;
FR-008 T012; FR-009 T004; FR-010 T006-T008; FR-011 T007; FR-012 T008; FR-013 T012. SC-001 T007, T008; SC-002 T007, T008;
SC-003 T008; SC-004 T010; SC-005 T012.

## Dependencies

T001-T003 before T004; T004 before T005-T006; T005 before T007-T010; T011 after T005; T012 last. US2 and US3 only add cases to the US1 CLI test.

## Parallel opportunities

T002 and T003; T006 with T007 (different files).

## Implementation strategy

MVP = US1 (T001-T008); US2 and US3 are test-case additions; polish regenerates catalogs.
