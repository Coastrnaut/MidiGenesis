# Tasks: Migrate E05 and E08 to the CLI with equivalence proofs (MG-945)

**Input**: Design documents from `specs/945-mg-945-migrate-e05-e08-to-cli/`
**Prerequisites**: plan.md, spec.md, research.md (Y1-Y9), data-model.md, contracts/entries-e05-e08.md
**Gate before Phase 2**: MG-907, MG-909, MG-900 and M1's shared entry files (tools/evidence/entries/entry.*,
recorded.*, pyjson.*) on main and merged into the branch. Until then only T001-T003 may run.
**Tests**: required by the spec (FR-014, FR-015, FR-017..FR-020, FR-022, FR-024). Shares tests/evidence/entries/m6/
with MG-946 (research Y8).
**Rules for every task**: equivalence on dev, synthetic and planted inputs only; never run a registered entry on
registered inputs or in registered mode; never read out/r6-holdout or its backup (prune out/r6-holdout before any
find/grep under out/ or the repository root); no provider or paid call; mg_core stays Qt-free; every CTest that runs an
`mg_evidence` verdict prints OK only on an ok outcome and sets `FAIL_REGULAR_EXPRESSION`, with a planted
failing-verdict test; no attribution lines or home paths in committed files; Python step lists stay 50-120 lines;
builds and ctest only through the build token at below-normal priority with `-j 8` and `--timeout 900`.

## Phase 1: Setup

- [X] T001 Wait for M1's shared entry files on main (check `git ls-tree origin/main tools/evidence/entries/entry.h`); then `git merge main`, commit the merge at once, re-run `cmake --preset windows-msvc-ninja` in the slot
- [X] T002 Record the oracle: the merge-base sha before the first script rewrite commit; export it with `mg_evidence equiv export --old-rev <sha> --out <build>/oracle --path scripts/experiments`; write the sha into the headers of docs/lab/engineering/rounds/round7/equivalence/e05.md and e08.md (shared with MG-946 T002) (done: oracle e1684be90 exported per entry folder by the CTest fixtures evidence.r7_oracle_e05/e08; sha in e05.md and e08.md)
- [X] T003 Create tests/evidence/entries/m6/ (CMakeLists.txt include, test_m6_entries.cpp skeleton, equiv.cmake, shims/ for the old-side Python shims, fixtures/e05, e08) and the one include line in the tests CMake list (if MG-946 has not already) (done: lead decision: Python harness tests/r6/r7/equiv_m6.py plus m6/CMakeLists.txt and real/ captures instead of test_m6_entries.cpp, equiv.cmake and shims/ (contract wording note))

## Phase 2: Foundational

- [X] T004 Add e05.cpp and e08.cpp to tools/evidence/CMakeLists.txt and one registration line each in tools/evidence/entries/entry.cpp; declare each entry's expected call plan for the MG-909 call-log check (FR-010): E05 a static plan from items-plan.json (lint per item, apply per invalid item with a completed lint), E08 data-dependent, so its check compares the old and new call logs (argv, order, count, timeout) on the same inputs in the simulated-store and replay comparisons and checks each history's calls against its script; add the registered-result rejection of `overrides` where the result check lives (MG-915 `mg_evidence result check`) or, if absent, M1's `entry check-result` (shared design D5), with one planted case per entry (FR-013) (done: call plans checked by the harness's call-log comparison against the oracle; registered-result rejection through M1's entry check-result, one planted case per entry)
- [X] T005 Confirm each src file:line of the contract's key table at the merge-base (src/cli/studio_catalog.cpp catalog, src/cli/studio_core.cpp envelope `error.code` and `revision`, src/cli/studio_branch.cpp `revision show`) and update contracts/entries-e05-e08.md only if a line moved (wording note, no FR change) (done: lines moved (studio_core.cpp:990-994 and 999-1004, studio_branch.cpp:284-298); wording note in the contract)
- [X] T006 Capture real studio outputs on S inputs for condition 9 with a sha256 manifest in tests/evidence/entries/m6/fixtures/captures/: `--help`, `plan lint` (exit 0, 4, 5 and 1 if reachable), `plan apply --replace --dry-run` (refused and accepted), workspace import, `info`, `plan apply` on a project, `branch create`, `branch merge`, `revision show --revision` and `--branch`, a reopen `info` on a locked or damaged workspace if reachable (done: captures in tests/evidence/entries/m6/real with manifest.json; lint exit 1 and a locked-workspace reopen not reachable on development inputs)
- [X] T007 Write the old-side shims in tests/evidence/entries/m6/shims/: `e05_shim.py` (sets PER_CLASS, wraps `mod.random.Random` with the SEED_SHIFT, runs `analyze(ctx)`), `e08_sim.py` (the old test's simulated store as a planted studio for both sides, clock shim: perf_counter steps 0.25 s, sleep no-op) and `e08_replay.py` (serves recorded replies, timeouts, workspace-import results and clock readings in call order; fails on the first argv, timeout or reading-count mismatch) (research Y3, Y6) (done: the planted studios and the E08 store, clock and replay live in equiv_m6.py; the old side is the oracle text bounded by line replacement, as in M3)

## Phase 3: User Story 1 - E05 (P1)

**Independent test**: `research.r7_equiv_e05`.

- [X] T008 [US1] Implement E05 constants and `describe` (SONGS, BRIEFS, PER_CLASS, P0, SEED_BASE, SEED_STRIDE, SEED_SHIFT, CLASSES with labels in order, RAW_TABLE_NOT_REPRESENTABLE verbatim; overridable PER_CLASS and SEED_SHIFT only) in tools/evidence/entries/e05.cpp
- [X] T009 [US1] Implement `entry step --entry E05 --step items`: the 18 rules with PyRandom draws in the Python call order and hand-written look-behind scanners, the frozen draw (seed 20261203 + 1000 (k + 1) + i, plus SEED_SHIFT for the draw only; start song (i mod 24) + 1, next song when the rule does not apply or leaves the text unchanged), UTF-8 item files, items-plan.json, and `entry.validation.class_not_applicable` (exit 5) when a class applies to no song (research Y1), in tools/evidence/entries/e05.cpp
- [X] T010 [US1] Implement E05 analysis: lint classification (`passed`, `rejected`, `internal` on exit 1, `excluded` on timeout or exit outside 0..10 with `timeout` / `crash exit N`), lint_code, apply visibility (null when the apply call did not complete), items.json, class rows (Wilson and rate rounded to 6 places), patch row and invisible list, internal rejects, per-class.json, secondary, primary (wilson, binomialExact p_less, binomialMde, false passes) and the outcome order not_estimable / support / contrary / null with the old reason texts, in tools/evidence/entries/e05.cpp
- [X] T011 [US1] Rewrite scripts/experiments/e05/analysis.py as a step list: catalog check, `entry step --step items`, per item `plan lint` and, for invalid items whose lint call completed, `plan apply ... --replace --dry-run`, steps.json, `entry analyze --entry E05`; keep the `RAW_TABLE_NOT_REPRESENTABLE` attribute; 50-120 lines
- [X] T012 [US1] Point tests/r6/e05/test_e05.py at the exported oracle (load path only)
- [X] T013 [P] [US1] Tests in tests/evidence/entries/m6/test_m6_entries.cpp: describe census and `RAW_TABLE_NOT_REPRESENTABLE` equal to the step list's attribute; generator identity for 18 of 18 classes against the oracle's `make_items` on development songs (registered formula: input construction only, no studio call, no estimate) and with the shifted seeds (pinned); refusals (5 recorded-input reasons); call-log extra and reordered call; overrides (2 planted); missing required key (`result.commands`, exit 5 naming key and file); raise-class case (a class applying to no song gives a run technical failure, as the old RuntimeError); key presence (done: in equiv_m6.py (generator identity at shift 0 x 50 and shift 10000000 x 6, refusals, call log, overrides, missing key, class_not_applicable raise, condition 9))
- [X] T014 [US1] Equivalence step in tests/evidence/entries/m6/equiv.cmake: S (development songs under main-01..24 on a planted root, PER_CLASS 2, SEED_SHIFT 10000000, both sides), P (planted replies: false pass above the bar, false reject, invisible patch, internal reject, crashed call; no invalid item observed), not_estimable (no `plan lint`), technical failure, not_run (missing predecessor); register `research.r7_equiv_e05` (OK only on ok verdict plus FAIL_REGULAR_EXPRESSION) and `research.r7_equiv_e05_failing_verdict` (WILL_FAIL); no S estimate written into any report (done: in equiv_m6.py and m6/CMakeLists.txt; the missing-predecessor not_run is the runner's analysis_missing path (runner_paths))

## Phase 4: User Story 2 - E08 (P1)

**Independent test**: `research.r7_equiv_e08`.

- [X] T015 [US2] Implement E08 constants and `describe` (SONGS, ALL_SONGS, OPS, N_HISTORIES, N_CALIBRATION, STEPS, P0, SEED, CAL_SEED, RETRIES, RETRY_WAIT, CALL_TIMEOUT, NEEDED, NOT_SCRIPTED, RAW_TABLE_NOT_REPRESENTABLE; overridable N_HISTORIES, N_CALIBRATION, SEED, CAL_SEED) in tools/evidence/entries/e08.cpp
- [X] T016 [US2] Implement `entry step --entry E08 --step calibration-scripts` and `--step history-scripts`: `script()` draws through PyRandom (choice over OPS and ALL_SONGS, merge-to-commit rule, `randrange(STEPS) + 1`, `random()`), the calibration `other` draw from a fresh generator, the fixed calibration steps, the medians of completed durations from recorded calibration calls and clock readings, `calibration_complete`, and per history moment = frac x median[op] (research Y4), in tools/evidence/entries/e08.cpp (done: the steps return their plans (no script files); history-scripts replays the recorded calibration)
- [X] T017 [US2] Implement E08 analysis: acceptance and head tracking from recorded replies (exit 0 with a top-level `revision`; exit 7 merge refused), recovery records (reopen time from clock readings, tries, lost reasons `never reopened (<code>)`, `unreadable exit N`, `hash changed`, states consistent / detected / undetected, null on a missed kill), exclusions with the old texts, histories.json, recovery-time median and p95, partial-write census with Wilson, missed kills, stops by op, calibration, not-scripted, primary (wilson, binomialExact p_less, binomialMde, ruleOfThree upper when k = 0, loss count, lost list), outcome and reason texts, the calibration not_estimable and no-history-observed records, in tools/evidence/entries/e08.cpp
- [X] T018 [US2] Rewrite scripts/experiments/e08/analysis.py as a step list: catalog and runner checks, `entry step --step calibration-scripts`, calibration histories, `entry step --step history-scripts`, the history loop (import, info, branch create, steps with accept read-back, stopped call with `timeout=moment`, recovery reopen and read-back calls) with clock readings at the old points written to steps.json `clock` and each workspace import listed in steps.json `import` with its exit, `entry analyze --entry E08`; 50-120 lines (else move History bookkeeping to `entry step --step next` with a byte-identity test, research Y5) (done: 119 lines; the clock readings go in steps.json as a flat clock list with per-call indices, and import_exit per history (the workspace import is a runner setup, not recorded by MG-909: divergence note))
- [X] T019 [US2] Point tests/r6/e08/test_e08.py at the exported oracle (load path only)
- [X] T020 [P] [US2] Tests in test_m6_entries.cpp: describe census; kill points (pinned: scripts, stop steps, fractions and moments equal the oracle's on the same recorded calibration); no-resend (pinned: after each kill the history's calls are only `info` and `revision show`, in the simulated, replay and real runs); exact binomial at n = 1000 (k = 0, 1, 10) and n = 6 equal to captured stats.py values (FR-024); refusals; call-log cases; overrides; missing required key (`result.content_hash` on an exit-0 `revision show`); raise-class case (workspace import raising with no binaries gives the same run technical failure as the old); key presence (done: in equiv_m6.py: n 1000 with k 0, 1 and 10, and n 6, through the whole analysis against stats.py; no-resend pinned on the planted store; the S replay checks argv and timeouts call by call)
- [X] T021 [US2] Equivalence steps in equiv.cmake: P simulated store with the clock shim (no loss, planted losses, half-present write, refused reopen, missed kills, missing command; N_CALIBRATION 3, N_HISTORIES 6), S bounded real run (development songs under main-01..24, SEED 31100000, CAL_SEED 31200000, 3 calibration, 6 histories) replayed through the old module, not_estimable (missing command; incomplete calibration), technical failure, not_run (missing predecessor); register `research.r7_equiv_e08` and `research.r7_equiv_e08_failing_verdict` (WILL_FAIL) (done: P store with 4 calibration and 30 histories, a raising workspace import, the S real run (3 and 6) replayed through the old module; research.r7_equiv_e08: OK (163 checks))

## Phase 5: User Story 3 - Evidence (P2)

- [X] T022 [US3] Write docs/lab/engineering/rounds/round7/equivalence/e05.md and e08.md: oracle sha, inputs and classes, per-field verdicts from `mg_evidence equiv`, failure-path records, constants census, required-versus-optional key census (every old silent default with its emitter citation), code-identity fields that may differ, E08 timing fields compared by replay, proposed path-map rows (old path, new command, commit, test names); no S estimate
- [X] T023 [US3] Source check for FR-001 (no generator, scoring, statistics, census, classification or random-draw function in the two scripts) and the 50-120 line bound, in test_m6_entries.cpp (done: in equiv_m6.py source_problems (banned function names, imports, 50-120 lines))
- [X] T024 [US3] Run the freeze check named on main (`freeze --check`) and record its OK line in each report (done: frozen: OK)

## Phase 6: Polish

- [X] T025 `git merge main`, commit, then one full Release ctest through the build token (`ctest --preset agent-ninja-release --timeout 900`) and the governance/docs subset; report per feature (done: main merged twice (the second for M2 MG-935..937), committed at once; targeted tests replace the full run under owner rule 2 of 2026-12-07: 387 tests (feature tests, ^evidence\., ^governance\., ^docs\., research.r6_e05/08/09/10/11), -LE generated-staleness: 385 pass, 2 skipped (corpus not on disk); governance.r6_pin_manifest fails until the lead adds pins entries for tests/evidence/entries/m6/real (generated file, not regenerated here); governance.r6_ledger_cpp_record_diff failed once under load and passed alone)
- [X] T026 Confirm `grep -c "\- \[ \]" specs/945-*/checklists/*.md` is 0, that no committed file contains an attribution line or a home path, and that no test, fixture or script names out/r6-holdout or its backup (done: 0 unchecked; no attribution line, no home path; no test, fixture or script names the holdout or its backup)

## Dependencies

- T001 gates everything after T003. T004-T007 before the story phases. US1 and US2 are independent after Phase 2
  (disjoint .cpp and script files; shared test program edited in separate sections). US3 needs US1 and US2.
- MG-946 shares T002-T003 and the m6 test folder.

## Parallel examples

- After T007: T008-T014 (E05) and T015-T021 (E08) in parallel; T013 and T020 are [P] test sections.

## Implementation strategy

- MVP: US1 (E05, no loop) proves the shared M6 test and equivalence plumbing; then US2 (loop, simulated store, replay).

## Phase 7: Convergence

- [X] T027 Record in docs/lab/engineering/rounds/round7/equivalence/e08.md that the workspace import is a runner setup (attempt kind `setup`), not an MG-909 listing row, and that E08 keeps its exit in steps.json `import_exit` and its durations as clock readings per FR-010 (partial)
- [X] T028 State in e05.md and e08.md that the old side is the oracle text bounded by line replacement (the M3 precedent, the oracle file itself unedited) per FR-015 (partial)
