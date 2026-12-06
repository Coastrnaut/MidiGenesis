# Tasks: E32 near-duplicate guard calibration and album duplicate rate (MG-792, R6-105)

**Input**: specs/792-mg-792-e32-near-duplicate-guard-calibration-and-album-d/ (spec.md, plan.md, data-model.md,
contracts/e32-analysis.md, research.md, quickstart.md)

**Tests**: required (preamble S5, test-first). Named test: `research.r6_e32` (tests/r6/e32/test_e32.py).

**Pre-build**: Phase 6 (run of record) stays unticked until MG-768, MG-769 and the route items (plan §Studio route)
have landed; development runs use the simulated studio CLI only.

## Phase 1: Setup

- [x] T001 Confirm E32 is frozen (entry hash in scripts/experiments/frozen.json equals the experiments-r6.md entry and
  f6124d8e94f0c3a6060eba1d1850085d1fdfbb2033e629604cbca6957b239119) and that scripts/experiments/multiplicity_registry.json
  keys E32 (`E32.primary`, member prefix `E32.secondary.`); record the check in tests/r6/e32/test_e32.py
- [x] T002 Register `research.r6_e32` in tests/r6/experiments.cmake (`python -I tests/r6/e32/test_e32.py`, pass regex
  `r6_e32: OK`, label research, timeout 600)

## Phase 2: Foundational (simulator and pure helpers)

- [x] T003 Write the simulated studio CLI and context (catalog, plant, album create/add-track/duplicates, auto album;
  crash and refusal plants; call log) in tests/r6/e32/test_e32.py
- [x] T004 Create scripts/experiments/e32/analysis.py with the docstring, constants (songs, types, seeds, MU 0.8,
  D_MDE 0.52, REUSE_RATE 0.05, FALSE_FLAG_UPPER 0.1, related-by-construction pairs) and the E04 fold rule `folds()`;
  test asserts the folds equal E04's

## Phase 3: User Story 2 - route refusal (P1)

**Independent test**: one catalog per removed route item; the refusal names it; 0 plant or guard calls.

- [x] T005 [US2] Tests: catalog without `auto album`, without the `lab plant` transform enum (each of `exact`,
  `transpose`, `re_rhythm`, `inner_voice`, `section_transplant`), without `album add-track` `song`, without `auto album`
  `guard`, without `album duplicates`: outcome `not_run`, reason starts `route_missing:` and names the item, calls ==
  [catalog read]; complete catalog: no refusal (tests/r6/e32/test_e32.py)
- [x] T006 [US2] Implement `ROUTE`, `route_missing(catalog)` and the refusal in scripts/experiments/e32/analysis.py

## Phase 4: User Story 1 - calibration, cross-fit, primary and outcome (P1)

**Independent test**: planted guard reports with hand-computed scores, thresholds, recalls, p and Wilson bounds.

- [x] T007 [US1] Tests: pair score = max ratio over representations (whole `resemblance` / whole threshold,
  `span_max` / span threshold, null thresholds skipped); flagged when score >= k (tie flagged)
- [x] T008 [US1] Tests: calibration picks the smallest candidate k with reuse false-flag share <= 0.05 on the
  calibration fold; k of fold A is computed from fold A pairs only (planting different fold B scores leaves it
  unchanged); calibration fold without reuse pairs or positives -> not_estimable
- [x] T009 [US1] Tests: support case (per-song recalls hand-computed, cluster_mean_t one-sided p, sign-test secondary,
  Wilson upper <= 0.1), null case (mean recall <= 0.8), contrary case (one type with recall 0; separately false-flag
  point estimate > 0.1), not_estimable (fewer than 2 songs), all numbers to 1e-9
- [x] T010 [US1] Tests: technical exclusions (crash, timeout, refused plant, unmeasured pair) are excluded and listed,
  never scored; related-by-construction pairs never become negatives; result passes run_experiment.validate (raw p only,
  secondary p values only in `secondaries` with `E32.secondary.*` ids); a song whose positives were all
  excluded leaves the primary and is listed; the result holds no absolute path and no credential-like field (FR-013)
- [x] T011 [US1] Implement pair building and studio calls (plant, album create, add-track, duplicates) with
  exclusions in scripts/experiments/e32/analysis.py
- [x] T012 [US1] Implement scoring, calibration, cross-fit, primary (cluster_mean_t, limit p, sign-test fallback),
  false-flag Wilson, per-type recall, comparison detectors with exact McNemar, RT-C18-1 AUC, outcome grading in
  scripts/experiments/e32/analysis.py

## Phase 5: User Story 3 - album duplicate rate guard off versus on (P2)

**Independent test**: planted per-album flagged-pair counts; paired Wilcoxon and HL hand-checked.

- [x] T013 [US3] Tests: per-brief means guard off and on, paired two-sided exact Wilcoxon p, HL shift (on minus off)
  with interval, arm C counts, crashed album runs excluded and listed (tests/r6/e32/test_e32.py)
- [x] T014 [US3] Implement part 2 (auto album with `--guard off|on` and arm C, then album duplicates) in
  scripts/experiments/e32/analysis.py

## Phase 6: Run of record (waits for MG-768, MG-769 and the route items)

- [ ] T015 Dry run `python -I scripts/experiments/run_experiment.py E32 --dry-run` on the evidence build: route complete
- [ ] T016 Registered run `python -I scripts/experiments/run_experiment.py E32 --bin-root {main}/out/r6-evidence/<commit>`
  from a clean tree; result files under docs/lab/engineering/rounds/round6/results/E-32/ (outcome, estimate, interval,
  raw p, MDE, weight contrast, family C18-R4, evidence build source commit); report the Back-to-the-paper field;
  every intended difference goes to deviations.md, never into plan.md (FR-011)

## Phase 7: Polish

- [x] T017 Divergence note: README section in tests/r6/e32/ stating the pre-build boundary, the route gaps and that the
  run of record waits for MG-768 and MG-769
- [ ] T018 Test-count check `ctest -N -R "^(research\.r6_e32)$"` = 1; run research.r6_e32 and the governance/docs
  tests; write evidence under .autonomy/evidence/MG-792/ (not committed); checklist count 0

## Dependencies

- T001-T002 -> T003-T004 -> US2 (T005-T006) -> US1 (T007-T012) -> US3 (T013-T014) -> T017-T018; Phase 6 after MG-768,
  MG-769 and the route items.
- No [P]: every task touches tests/r6/e32/test_e32.py or scripts/experiments/e32/analysis.py.

## Implementation strategy

MVP = US2 + US1 (the registered primary and its refusal); US3 adds the part 2 secondary. Tests first in each phase.
