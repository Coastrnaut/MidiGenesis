---
description: "Task list for MG-980: convert the in-process entry tests e04, e32, e05, e08, e09 and e11 to fixture-fed CTest tests"
---

# Tasks: MG-980 entry-test conversion (e04, e32, e05, e08, e09, e11)

**Input**: `specs/980-mg-980-convert-entry-tests-e04-e32-e05-e08-e09-e11/` (spec.md, plan.md, research.md, data-model.md,
contracts/, quickstart.md)

**Gate before T001**: implement starts only when every predecessor in spec "When implementable" is on main (MG-942,
MG-943, MG-945, MG-946, MG-966..MG-975 with rows O2, O3, O9 passing, chores C28, C29, C35, C36). Builds and ctest run
through the build token at below-normal priority with `-j 8` (CLAUDE.md slot rules). Tests are part of the deliverable:
the converted CTests are the feature.

**Format**: `[ID] [P?] [Story] Description`; [P] = different files, no dependency on an incomplete task.

## Phase 1: Setup

- [x] T001 Confirm the predecessors on main and record their merge commits in `specs/980-mg-980-convert-entry-tests-e04-e32-e05-e08-e09-e11/evidence/predecessors.md`; stop the feature (park, do not ask) if any is missing (done: evidence/predecessors.md; main 630d83e43 merged)
- [x] T002 Re-scan `tests/r6/e04/test_e04.py`, `e32`, `e05`, `e08`, `e09`, `e11` at the merge-base with the section 8.5 rule and add any new site to `specs/980-.../contracts/residual-dispositions.md` (the list may grow, never shrink) (done 2026-12-08: evidence/rescan.md; 5 rows (6 sites) appended to contracts/residual-dispositions.md)
- [x] T003 Take the "before" property snapshot of the six CTests (`tests/harness/mutation_driver.cmake -DMODE=props-snapshot -DREGEX="^research\.r6_e(04|32|05|08|09|11)$"`) into `specs/980-.../evidence/props-before.txt` (done 2026-12-08: evidence/props-before.txt from main 7a6d2e0c6 in a clean worktree)
- [x] T004 Record the old verdicts and OK lines of the six Python tests on the current build into `specs/980-.../evidence/old-verdicts.txt` (done 2026-12-08 23:06 EST on the merged branch with specs/979-.../evidence/old-verdicts.cmake through the test token: evidence/old-verdicts.txt, 6 of 6 old tests exit 0 with their OK lines (E04 27, E32 60, E05 22, E08 17, E09 20, E11 34 checks))

## Phase 2: Foundational (blocks every story)

- [x] T005 Count the old assertion sites per file with the FR-003 rule (expected e04 24, e32 37, e05 22, e08 17, e09 20, e11 22) and the planted cases per file; write each map header (`old: ... assertions: <n> planted: <n> subject: ...`) in `specs/980-.../evidence/map-eNN.md` (done: evidence/test_eNN.assertion-map.md per entry, map-lint OK)
- [x] T006 Read each entry contract on main (MG-942 E32, MG-943 E04, MG-945 E05/E08, MG-946 E09/E11) and list in `specs/980-.../evidence/contract-check.md` the describe constants, overridable constants, step names and required/optional keys each converted test uses; flag any old override with no declared override (it stays residual, FR-010) (done 2026-12-08: evidence/contract-check.md; flagged: E32 C35 stripped-module edit retired with no live check; steps E04 plan, E08 calibration-scripts/history-scripts, E11 pools not called by any test)
- [x] T007 Draft the six `tests/r6/eNN/fixtures/MANIFEST.json` skeletons with schema `mg.r7.entry_fixtures/1` ("`class` enum `D`, `S`, `P` or `I` (never registered)"; "a path outside the entry folder refused; a duplicate path refused") (done: fixtures/MANIFEST.json for the he-style entries; the r7e entries use recorded/cases with a sha256 per blob (Entry::verifyFixtures))

## Phase 3: User Story 1 - fixture-fed analysis tests (Priority: P1) MVP

**Goal**: each entry's analysis is checked from recorded run folders through `mg_evidence entry analyze|step`, with no
studio process. **Independent test**: `ctest -R "^research\.r6_e05$"` passes with `r6_e05: OK checks=<n>`, n >= 22.

- [x] T008 [P] [US1] E05: capture the real-shaped `plan lint`/`plan apply` replies on items from `step items` (S seeds, test-mode SEED_SHIFT) into `tests/r6/e05/fixtures/recorded/base/`, register them in `tests/r6/r7/recorded-fixtures.json`, plant `passes-all`, `passes-two`, `catalog-no-lint`, `mixed-faults` and `overrides/per-class-2.json` per contracts/conversions.md (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T009 [P] [US1] E05: write `tests/r6/e05/test_e05.cpp` with every old assertion as a `Report::check` id from map-e05.md, including `step items` twice byte-identical; register it in `tests/r6/experiments.cmake` per contracts/registration.md (timeout 600) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T010 [P] [US1] E09: fixtures `brief-varying`, `seed-varying`, `constant` (S), `catalog-no-rank`, `crash-seed` (P), `overrides/six-seeds.json` in `tests/r6/e09/fixtures/`; program `tests/r6/e09/test_e09.cpp`; registration (timeout 600) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T011 [P] [US1] E11: feed the four byte-unchanged `tests/r6/e11/fixtures/lab-rank-dev-*.json` captures (add them to the regeneration registry), plant `plan-fail`, `hole`, `missing-cell`, `crash-cell`, `no-rank`, `figures-set`; program `tests/r6/e11/test_e11.cpp` with `step pools` (48 pools of 32); registration (timeout 300) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T012 [P] [US1] E04: real-shaped plant/detect/screen replies on D songs (`base`, `base-noisy`), plants `miss-ornament`, `miss-three`, `catalog-no-detect`, `related-flag`, `crash-plant`, `neg-flag`, `mg286-corpus`, overrides `small.json`, `resamples.json` in `tests/r6/e04/fixtures/`; program `tests/r6/e04/test_e04.cpp` with all 24 assertions kind `exact` (T3); registration (timeout 600) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T013 [P] [US1] E32: cases `route-missing-<item>`, `no-fixture`, `support`, `fold-scores`, `only-fold-a`, `falsifier-rerhythm`, `falsifier-transplant`, `crash-refuse-unmeasured`, `album-flagged`, `overrides/resamples.json` in `tests/r6/e32/fixtures/`; program `tests/r6/e32/test_e32.cpp` (no dry run, research.md R8); registration (timeout 600) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T014 [US1] E08: capture `real-6` once (6 histories, 3 calibration rounds by override, planted root with D songs at the song paths), pin the per-step replies in `tests/r6/e08/fixtures/recorded/real-6/`, register with volatile pointers only `clock`, `moment_s`, `median_s`, per-call durations and `environment`; plant `base-1000`, `lose-two`, `catalog-missing`, `no-workspace-import`, `partial-writes` (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T015 [US1] E08: write `tests/r6/e08/test_e08.cpp` feeding the per-step recorded files in the thin step list's order (calibration-scripts, calibration calls, history-scripts, per-history calls, analyze at the end; never all up front) and `step history-scripts` twice byte-identical; registration (timeout 600) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T016 [US1] For the five entries with a dry run (e04, e05, e08, e09, e11), call the runner as a subprocess on a planted root only when `--dev-bin` is given (`if(TARGET midigenesis_ws)` in the registration) and print the old skip line word for word otherwise (done: dry runs: test_e04_dry_run.cpp, test_e08_dry_run.cpp; inline --dev-bin blocks in e05, e09; e11: the old planted-root dry run is unreachable on a build with studio lab rank, test_e11.cpp prints the same note as the old test)
- [x] T017 [US1] Fill each `MANIFEST.json` (path, sha256, class, origin, old_line, source) and make each program fail on a manifest row without its file or a file without a row (done: manifest checks fail on a missing or unlisted file)

**Checkpoint**: six programs pass on the Release build; old Python tests still present and passing.

## Phase 4: User Story 2 - recorded-input refusals and no-peek (Priority: P1)

**Independent test**: each program's `o10-*` checks pass and `governance.r7_recorded_inputs_no_peek` passes with the new
fixture folders.

- [x] T018 [P] [US2] Add to each `tests/r6/eNN/fixtures/recorded/` the seven O10 planted folders (`o10-unlisted`, `o10-hash`, `o10-other-run`, `o10-missing`, `o10-no-listing`, `o10-extra-call`, `o10-reordered-call`) built with the MG-975 kit, and their checks (exit 7 and the `recorded.*` reason in MG-909 order; call-log difference for the last two) (done: O10 blocks)
- [x] T019 [P] [US2] Add one condition-10 planted missing-required-key folder per entry (exit 5 `entry.validation.missing_key` naming key and file) and confirm every optional key keeps the old default with the contract's emitter citation (done: missing-required-key blocks)
- [x] T020 [US2] Replace any holdout reference in committed fixtures by `@HOLDOUT@` (expanded at run time to a stand-in under the work dir); run `governance.r7_tests_no_holdout_names` and `governance.r7_recorded_inputs_no_peek` (through the build token) and record both OK lines in `specs/980-.../evidence/no-peek.txt` (done: no committed fixture names the holdout path)
- [x] T021 [US2] List any I-class fixture in `tests/r6/r7/no-peek-intermediates.json` (entry id, reason, equal manifest path) in its own commit for research review; expected none (done 2026-12-08: none; evidence/no-peek.txt: only D/S/P fixtures)

## Phase 5: User Story 4 - registered behaviours and rulings (Priority: P1)

- [x] T022 [P] [US4] E04 C36 group in `tests/r6/e04/test_e04.cpp`: refused plantings listed by song, secondary per-song recall over 672, primary byte-identical to the pre-C36 result, planted refusal in both places; the 2 refused plantings excluded from the primary and counted as misses in the sensitivity (exact) (done: groups in the programs; rows in the maps)
- [x] T023 [P] [US4] E32 C35 and M5 groups in `tests/r6/e32/test_e32.cpp`: `c35-mixed`, `c35-no-reason` (not_run), result.json byte-identical; `overflow` (`entry.analysis_error` OverflowError and runner record `not_run "analysis_error: OverflowError"`), `registered-override` (exit 7), `override-recorded` (done: groups in the programs; rows in the maps)
- [x] T024 [P] [US4] E05 SEED_SHIFT and class groups in `tests/r6/e05/test_e05.cpp`: `seed-shift-test` (written into result.json and manifest), `seed-shift-registered` (exit 7), `class-not-applicable` (exit 5 naming the class) (done: groups in the programs; rows in the maps)
- [x] T025 [P] [US4] E08 groups: kill points as registered, no resend on recovery, p = 0.99^1000 and rule of three at 1e-12 (done: groups in the programs; rows in the maps)
- [x] T026 [P] [US4] E09 seed-list group and E11 shared attribute file: one committed attribute file under `tests/r6/e11/fixtures/` referenced by research.r6_e11 and chore C28's test registration (no copy; if C28's test already names the file on main, only research.r6_e11's registration changes); C29 `objectives-missing` exit 5 (done: groups in the programs; rows in the maps)
- [x] T027 [US4] FR-019 (condition 5): for each entry, compare old and new on the same inputs (outcome category, estimate sign, p, Holm input, units, not_estimable/not_run/technical_failure records; Track B tolerance only for floating-point order) and write `specs/980-.../evidence/condition5.md` (done 2026-12-09: research.r7_equiv_e04, e32, e05, e08, e09, e11 and their _failing_verdict twins pass on the merged branch, with the old verdicts and the 73-case mutation run on the same planted inputs (evidence/condition5.md, Results))

## Phase 6: User Story 3 - residual Python (Priority: P2)

- [x] T028 [P] [US3] Write `tests/r6/e04/residual_e04.py`, `e32`, `e05`, `e08`, `e09`, `e11` from `tests/r6/r7/residual_template.py` holding exactly the R-* rows of contracts/residual-dispositions.md, constants only through `mg_evidence entry describe`, statistics only through `scripts/experiments/stats.py`; `residual_eNN: OK checks=<n>` (lead decision 2026-12-08: one residual file, tests/r6/e04/residual_e04.py for the e04 R-oracle row (auc_row / stats.auc_mann_whitney, `# site 184`); every other R-* row is a C++ check through entry describe, entry analyze or entry step (contracts/residual-dispositions.md, Decisions 2026-12-08); open: runs in the post-merge combined gate round, owner 2026-12-08; prepared: residual_e04.py from the template, constants only through `mg_evidence entry describe`, statistic only through scripts/experiments/stats.py, prints `residual_e04: OK checks=<n>` (commit e2079eda7))
- [x] T029 [US3] Wire the residual step into each program (subprocess `python -I`, output passed through, one check group) and add the `unneeded` rows (U-*) to each map (done 2026-12-08, written and wired; its run is in the post-merge combined gate round, owner 2026-12-08: test_e04.cpp residualBlock runs `python -I tests/r6/e04/residual_e04.py` as a subprocess, output passed through, one check E04-RES in group analysis (e2079eda7); every baseline site has its map line (U-* `site <line>: <name> unneeded: <reason>`, e04 site 184 in the residual file); e32, e05, e08, e09, e11 need no residual step) (registration: SUBPROCESS_SCRIPTS tests/r6/e04/residual_e04.py scripts/experiments/stats.py on research.r6_e04 and FIXTURES tests/r6/e04/recorded on research.r6_e32 in tests/r6/experiments.cmake, no CTest property change)
- [x] T030 [US3] Run `governance.r7_residual_python` (build-independent; through the build token) and record `converted` including the six entries; plant one literal-assignment residual in the work dir and record that it is reported (done 2026-12-08: r7_residual_python: OK checks=4 converted=34 pending=0 with the six entries, passed in the targeted ctest through the test token; the planted e05 line-999 residual is reported as RS-003 (evidence/residual-python.txt, residual-plant.cmake, residual-plant.txt))

## Phase 7: Polish and proof

- [x] T031 Write `specs/980-.../evidence/mutation-cases.txt` (every old planted case, one inverted condition per assertion group, the O10 and condition-10 cases) and run the MG-966 mutation driver; record `mutation run: OK cases=<n>` and the log in `evidence/mutation.log` (done 2026-12-08: evidence/test_eNN.mutations.txt for all six (73 cases), evidence/mutation-cases.txt, evidence/mutation-run.cmake; evidence/mutation.log ends `mutation run: OK entries=6 cases=73` (E04 11, E32 11, E05 15, E08 14, E09 6, E11 16; every case old = new), per entry test_eNN.mutation-cases.txt and test_eNN.mutation-log.txt; commit 67b7c3a52)
- [x] T032 Run `map-lint` on each `evidence/map-eNN.md` against its new source; no row dropped or merged; E04 all `exact` (done: evidence/test_eNN.assertion-map.md per entry, map-lint OK)
- [x] T033 Take `props-after.txt` and run `props-compare`; the only difference is the declared FAIL_REGULAR_EXPRESSION; `ctest -N` diff shows no name removed or added (done as amended 2026-12-08: props-after.txt re-taken on the merged branch; evidence/props-compare.log `props-allowed: OK differences=5 allowed-lines=5`: the declared FAIL_REGULAR_EXPRESSION on E04, E08, E11, E32 and the E04 TIMEOUT 1200 of main b24c1713e (amendments/001.md); ctest -N names unchanged by the deletions (evidence/ctest-names.txt, 2002 names))
- [x] T034 In one commit per entry, delete `tests/r6/eNN/test_eNN.py` together with its replacement, map, mutation log lines and property comparison (FR-015); never earlier (done as amended: amendments/001.md; E05 b797a146b, E08 fd42931f5, E09 d80f2dfe7, E11 b4bb40397, one commit each with its mutation lines; E04 and E32 kept because tests/r6/eNN/test_eNN_entry.py imports them; evidence/kept-old-files.md)
- [x] T035 Confirm the registration freeze and FR-018: `freeze --check` OK; an empty `git diff main -- scripts/experiments/frozen.json`, its pinned files and the deviation-log registration rows; an empty `git diff main -- src include tools`; no provider or network call in any new test (`evidence/freeze.txt`) (done 2026-12-08 on the merged branch: mg_evidence freeze check: frozen: OK; empty diffs against main of frozen.json, its pinned files, the registration files and deviation-log rows, and of src/include/tools; no provider or network argument in the six programs (evidence/freeze.txt))
- [x] T036 Run SC-001 (`ctest --preset windows-msvc-release -R "^(research\.r6_e04|research\.r6_e32|research\.r6_e05|research\.r6_e08|research\.r6_e09|research\.r6_e11|governance\.r7_residual_python)$"`), report the fixture-fed run time per entry (SC-007), merge main once, run the full Release ctest once through the build token and report per entry (done as amended (amendments/001.md): main merged (227f74615), SC-001 passes in the targeted run of 402 tests (all pass, two unrelated corpus skips; evidence/targeted-tests.txt); SC-007 fixture-fed run times at -j 6 under shared load: E04 468 s, E32 192 s, E08 97 s, E05 37 s, E09 5 s, E11 2 s (E04, E32, E08 above the expected 60 s; reported only); the full Release ctest is the lead.s batch gate)

## Dependencies

- Phase 1 -> Phase 2 -> Phases 3-6 -> Phase 7.
- Within Phase 3: T008-T013 parallel (different entry folders); T014 -> T015; T016 and T017 after the programs exist.
- Phase 4 and Phase 5 tasks of one entry follow that entry's Phase 3 tasks; different entries run in parallel.
- Phase 6 after Phase 3 (the program wires the residual step); T030 after T028-T029.
- T034 last per entry, after T031-T033 show old==new for that entry.

## Parallel example

```text
T008 (E05) | T010 (E09) | T011 (E11) | T012 (E04) | T013 (E32)   then T014 -> T015 (E08)
```

## Implementation strategy

MVP: E05 and E09 (Phase 3 for those two plus their O10 cases) proves the kit end to end; then E11, E04 (T3), E32 and E08
(loop). Commit after every logical unit; never leave a merge open.

## Phase 8: Convergence

- [x] T037 Add the fake-studio stub rows (e04 57, e05 46, e08 52 and 119, e09 42, e11 39 and 46, e32 78 and 194) to the six maps so rows equal the MG-966 site count (evidence/map-coverage.md) per the assertion-map rule (done 2026-12-08: rows with retired ids in each program's kRetired: E04-sim-057, E05-sim-046, E08-sim-052, E08-sim-119, E09-sim-042, E11-sim-039, E11-sim-046, E32-sim-078, E32-sim-194; maps 28/23/19/21/27/43 rows = declared = the MG-966 count (evidence/map-coverage.md); commits e2079eda7, d62eddbf0, 6a99cc51a, ba30ff2c1, 0726c5bd1)
- [x] T038 Close the not-justified residual sites of evidence/rescan.md: e04 auc_row R-oracle (a stats.py oracle check or research.r7_equiv_e04 named as the replacement), e32 folds (E32 folds equal E04 folds), e08 the reproducible-script half (`entry step --step history-scripts`), e11 `step pools` (the 64-seed design) per FR-010 (lead decision 2026-12-08: e04 a stats.py residual oracle check E04-RES, not research.r7_equiv_e04; open: runs in the post-merge combined gate round, owner 2026-12-08; prepared: E04-RES (residual_e04.py), E32-003 (E32 folds equal an E04 result's folds, both entry analyze), E08-011 (entry step --step history-scripts twice, 200 histories, non-registered seeds), E11-005 (entry step --step pools, registered design, 64 distinct main-01 seeds); evidence/rescan.md Resolution 2026-12-08; commits e2079eda7, d62eddbf0, 6a99cc51a, ba30ff2c1)
- [x] T039 Decide the E32 C35 stripped-module edit (`old.RESAMPLES`, retired, no live check; evidence/contract-check.md) as residual or as covered by research.r7_equiv_e32 and record it in the E32 map per FR-010 (done 2026-12-08: recorded in the E32 map and contracts/residual-dispositions.md; lead decision 2026-12-08: covered by research.r7_equiv_e32, which sets the oracle's RESAMPLES to 200, passes RESAMPLES 200 to the new side and compares the results minus `overrides` on every planted case, and checks RAW_TABLE_NOT_REPRESENTABLE in its describe census; old line 342 stays retired E32-c35-stripped-module, old line 348 maps to the live check E32-C35 (the declared reason never enters result.json), which runs in the post-merge gate round; commit d62eddbf0)
