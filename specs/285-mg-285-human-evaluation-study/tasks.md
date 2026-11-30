# Tasks: MG-285 Human evaluation study

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/human-study-api.md](contracts/human-study-api.md)

Test-first: tests are written before the implementation and a red build log is recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-285`) and confirm the frozen v1 hash with `python -I scripts/protocol_check.py check` (FR-010)

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `tests/unit/test_paired_stats.cpp`: hand-computed signed-rank cases (no ties, ties, zeros, all zero, n < 6 floor), Holm adjusted p and fixed family with not-run cells p = 1, rank-biserial, bootstrap determinism, degenerate count and quantile7 (FR-001..FR-003, FR-012)
- [X] T003 [P] Write `tests/core_standalone/evaluation_check.cpp` (Qt-free) and register `core.evaluation_standalone` in `tests/CMakeLists.txt` (FR-011)
- [X] T004 [P] Write `tests/oracles/study_stats_oracle.py` (stdlib, brute-force 2^n enumeration, Holm, r) and register `oracle.study_statistics` with `study_tool` in `tests/CMakeLists.txt` (SC-001)
- [X] T005 Header-only declarations `include/midigenesis/analysis/paired_stats.h`; build fails at link time; record `.autonomy/evidence/MG-285/red-phase-build.log` (Constitution V)
- [X] T006 Implement `src/analysis/paired_stats.cpp`: exact DP over doubled ranks (<= 300 non-zero pairs), normal approximation with tie correction above, Holm, rank-biserial, percentile bootstrap with RandomStream and definition-7 quantiles (FR-001..FR-003)

## Phase 3: User Story 1 - Preregistered analysis (P1)

**Independent test**: synthetic shift detected, null rate near alpha, byte-identical reports.

- [X] T007 [US1] Write analysis tests in `tests/unit/test_human_study.cpp`: synthetic shift detection >= 95% of 200 replications, null rejection 0.02..0.08 of 400, report labelled "synthetic-test: not human evidence", mixed provenance labelled, missing arm -> not run, determinism (SC-002, SC-003, FR-005)
- [X] T008 [US1] Implement `RatingData`, JSON load/save (`midigenesis.study-ratings` v1), rater combination mean + median sensitivity, `analyze`, `reportToJson` in `src/analysis/human_study.cpp` and `include/midigenesis/analysis/human_study.h` (FR-004, FR-005, FR-012)
- [X] T009 [US1] Implement `synthesize` (always `synthetic-test`) and `simulatePower` with Monte Carlo SE in `src/analysis/human_study.cpp` (FR-009)
- [X] T010 [US1] Implement `tests/tools/study_tool.cpp` (`analyze`, `power`, `synthetic-demo`, `signed-rank`) and build it in every preset (SC-001)

## Phase 4: User Story 2 - Volunteer package (P1)

**Independent test**: extended forms for every slot; refusals with documented codes; protocol check passes.

- [X] T011 [US2] Write form tests in `tests/unit/test_human_study.cpp`: all scales and consent line present, `study.no_consent`, `study.bad_form` (out of range, partial, wrong rater, bad provenance), `study.not_locked`, `study.duplicate_rater`; tests never read `docs/protocol/prompts/holdout.json` (FR-007, SC-004)
- [X] T012 [US2] Implement `studyScales`, `extendedFormCsv`, `parseExtendedForm`, `ratingData` in `src/analysis/human_study.cpp` (FR-007)
- [X] T013 [P] [US2] Add `docs/protocol/preregistration-v2.json` (draft, predecessor 1, rationale, rater combination, test details, family, bootstrap details, exploratory/usability scales, sample size) and append the draft v2 entry to `docs/protocol/index.json` leaving the v1 entry byte-identical (FR-004, FR-010, FR-013)
- [X] T014 [P] [US2] Write `docs/protocol/human-study/README.md`: information sheet, consent text, instructions, questionnaire, usability questionnaire, session plan, analysis, sample-size justification, limitations (FR-006)

## Phase 5: User Story 3 - Status and sample limits (P2)

**Independent test**: status record owner-blocked with no data; checker refuses a record with data while pending.

- [X] T015 [US3] Add negative cases to `tests/scripts/test_protocol_check.py` (status with participants/ratings while blocked, bad status, missing status file tolerated) (FR-008)
- [X] T016 [US3] Add the human-study status check to `scripts/protocol_check.py` and write `docs/protocol/human-study/status.json` (owner-blocked, 0 participants, 0 ratings, prerequisites) (FR-008, FR-013)
- [X] T017 [US3] Run `study_tool power` for 4, 8 and 12 raters and record the labelled simulation table in `docs/protocol/human-study/README.md` (FR-009)

## Phase 6: Polish

- [X] T018 [P] Register S114 Wilcoxon, S115 Efron, S116 Kerby in `docs/research/sources.json`, `docs/research/source-register.md`, `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py`
- [X] T019 [P] Update `docs/protocol/protocol.md` file table and limitations for v2 draft and human-study package
- [X] T020 Build Debug/Release (/W4 /WX), run targeted ctest and core-only preset, save `.autonomy/evidence/MG-285/feature-check.log`

## Dependencies

T001 -> T002..T005 -> T006 -> US1 (T007..T010) -> US2 (T011..T014) -> US3 (T015..T017) -> T018..T020.
US2 forms depend on US1 `RatingData`; documentation tasks marked [P] are independent files.

## Parallel example

T002, T003, T004 in parallel (different files); T013, T014 in parallel; T018, T019 in parallel.

## Implementation strategy

MVP = Phase 2 + US1 (verified statistics). Then the package (US2) and the status record (US3).

## Phase 7: Convergence

- [X] T021 Add a test in tests/unit/test_human_study.cpp that drops one stimulus's ratings and checks the pair is excluded and counted per Spec Edge Cases (partial)
