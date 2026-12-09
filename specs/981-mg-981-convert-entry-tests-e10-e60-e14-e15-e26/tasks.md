---
description: "Task list for MG-981: convert the in-process entry tests e10, e60, e14, e15 and e26 to fixture-fed CTest tests"
---

# Tasks: MG-981 entry-test conversion (e10, e60, e14, e15, e26)

**Input**: `specs/981-mg-981-convert-entry-tests-e10-e60-e14-e15-e26/` (spec.md, plan.md, research.md, data-model.md,
contracts/, quickstart.md)

**Gate before T001**: every predecessor in spec "When implementable" is on main (MG-946, MG-947 with MG-922, MG-948 with
chores C22 and C30, MG-966..MG-975 with rows O2, O3, O9 passing; the OA runner MG-950..952 for E15's poller rows), and
MG-980 has landed on the group branch. Builds and ctest run through the build token, below-normal, `-j 8`.

## Phase 1: Setup

- [x] T001 Record the predecessor merge commits in `specs/981-mg-981-convert-entry-tests-e10-e60-e14-e15-e26/evidence/predecessors.md`; park (do not ask) if any is missing (done: evidence/predecessors.md; main 630d83e43 merged)
- [x] T002 Re-scan `tests/r6/e10/test_e10.py`, `e60`, `e14`, `e15`, `e26` at the merge-base (section 8.5 rule plus the `mod2`, `self.mod` and `RX` aliases) and extend `specs/981-.../contracts/residual-dispositions.md` (done 2026-12-08: evidence/rescan.md; 5 sites appended to contracts/residual-dispositions.md)
- [x] T003 Take the "before" property snapshot (`-DMODE=props-snapshot -DREGEX="^research\.r6_e(10|60|14|15|26)$"`) into `specs/981-.../evidence/props-before.txt` (done 2026-12-08: evidence/props-before.txt from main 7a6d2e0c6 in a clean worktree)
- [x] T004 Record the old verdicts and OK lines into `specs/981-.../evidence/old-verdicts.txt` (done 2026-12-08: re-run on slot-2 through the test token: 5 of 5 pass with their OK lines (e10 without studio binaries, amendments/002.md section 3; E15 passed its 100 ms polling check and its full default part in 1252 s, no stack overflow); evidence/old-verdicts.txt, commit 74b4e0fa4)

## Phase 2: Foundational

- [x] T005 Count old assertion sites with the FR-003 rule (expected e10 28 incl. 5 from `raw_table_checks`, e60 23, e14 35, e15 38, e26 21) and planted cases; write each map header in `specs/981-.../evidence/map-eNN.md` (done: evidence/test_eNN.assertion-map.md per entry, map-lint OK)
- [x] T006 Read the MG-946/947/948 contracts on main and list in `specs/981-.../evidence/contract-check.md` the describe constants, overridable constants (E10 SONG_IDS, SEEDS; E60 SONG_IDS), steps and required/optional keys; record whether E26 offers a test-mode judgement surface (R11) (done 2026-12-08: evidence/contract-check.md; E26 offers a test-mode judgement surface (e26.cpp:346, 362-436), R11 answered)
- [x] T007 Draft the five `tests/r6/eNN/fixtures/MANIFEST.json` skeletons (`mg.r7.entry_fixtures/1`; "`class` enum `D`, `S`, `P` or `I` (never registered)"; E10 rows D or P only) (done: fixtures/MANIFEST.json for the he-style entries; the r7e entries use recorded/cases with a sha256 per blob (Entry::verifyFixtures))

## Phase 3: User Story 1 - fixture-fed analysis tests (Priority: P1) MVP

**Independent test**: `ctest -R "^research\.r6_e14$"` passes with `r6_e14: OK checks=<n>`, n >= 35.

- [x] T008 [P] [US1] E14: run folders around the seven byte-unchanged `tests/r6/e14/fixtures/provider-send-mock-*.json`, plus `grid`, `rt-c12-2`, `cell-<k>`, `label-wrong`, `resend`, `resend-timeout`, `nondeterministic-repeat`, `crash-cell`, `no-policy-option` in `tests/r6/e14/fixtures/recorded/`; program `tests/r6/e14/test_e14.cpp` (`step plan` schedules); registration (timeout 300) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T009 [P] [US1] E60: planted small root (R12: small cases file pinned by sha256) plus `base`, `stale-commits`, `refuse-control`, `crash-case`, `import-fails`, `one-note`, `overrides/two-workspaces.json` (SONG_IDS; test mode only), and the `step cases` checks on the real and a planted differing cases.json; program `tests/r6/e60/test_e60.cpp`; registration (timeout 600) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T010 [P] [US1] E10: D captures (dev campaign results, adherence replies on dev sidecars) and plants `equal`, `random-more`, `guard-more`, `no-guard-switch`, `no-adherence`, `crash-job`, `raw-table` and `overrides/small.json` (SONG_IDS, SEEDS; test mode only); program `tests/r6/e10/test_e10.cpp` with the five C13 raw-table checks and `step campaigns` request checks; registration (timeout 900; `--dev-bin` only `if(TARGET midigenesis_ws AND TARGET midigenesis)`) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T011 [P] [US1] E26: committed planted arm run folders (`arms-base`, `change-mid`, `extra-file`, `lineage`, `impure-control`, `undetected-control`), bundles built at test time with `mg_evidence bundle write`; program `tests/r6/e26/test_e26.cpp` using the test-mode surface if T006 found one; registration (timeout 1800; no `--dev-bin`) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T012 [US1] E15: analysis fixtures `clean`, `endpoint`, `bound-only`, `undeclared-category`, `falsifier-over-unobserved`, `echo`, `missing-category`, `poll-error`, `no-flow` in `tests/r6/e15/fixtures/recorded/`; program `tests/r6/e15/test_e15.cpp` keeping the poller part as a runner subprocess with the planted loopback child; registration (timeout 3600, PROCESSORS 2) (done: single-binary run of mg_core_tests r6_eNN on the Release build passes)
- [x] T013 [US1] Dry-run parts of e10, e60, e14, e15 as runner subprocesses only with `--dev-bin`; old skip lines word for word; E26's `EntryRoot("E26")` run as an unconditional runner subprocess (done: dry-run parts with --dev-bin: inline in e10, e60, e14; test_e15_dry_run.cpp)
- [x] T014 [US1] Fill each `MANIFEST.json` and make each program fail on a missing file or an unlisted file; register real-shaped fixtures in `tests/r6/r7/recorded-fixtures.json` (done: manifest checks fail on a missing or unlisted file)

## Phase 4: User Story 2 - recorded-input refusals and no-peek (Priority: P1)

- [x] T015 [P] [US2] Seven O10 planted folders per entry with checks (exit 7 and `recorded.*` in MG-909 order; call-log difference); for E26 on its recorded pipeline steps (arms.json, control.json, bundle files) (done: O10 blocks)
- [x] T016 [P] [US2] One condition-10 planted missing-required-key folder per entry (E14 `drop-terminal-state`), exit 5 naming key and file; optional keys keep old defaults with the emitter citation (done: missing-required-key blocks)
- [x] T017 [US2] `@HOLDOUT@` in any committed fixture naming the holdout; run `governance.r7_tests_no_holdout_names` and `governance.r7_recorded_inputs_no_peek`; record OK lines in `specs/981-.../evidence/no-peek.txt`; no I-class fixture expected (done 2026-12-08: governance.r7_tests_no_holdout_names (OK files=15238) and governance.r7_recorded_inputs_no_peek (OK checks=16) passed; no committed fixture names the holdout, no I-class fixture; evidence/no-peek.txt, evidence/targeted-tests.txt, commit becfd6e67)

## Phase 5: User Story 4 - registered behaviours and rulings (Priority: P1)

- [x] T018 [P] [US4] E10 groups: arm budget equality (24 evaluations per search arm, no early stop, guard only in the guarded arm), C13 raw table, D-only manifest (done: groups in the programs; rows in the maps)
- [x] T019 [P] [US4] E60 groups: stale-base refusal (`ws.service.stale`, rate 1.0, support; committing stale case gives contrary), `not_observed` (done: groups in the programs; rows in the maps)
- [x] T020 [P] [US4] E14 groups: 21 cells against EXPECTED, 10-repeat determinism (planted differing repeat names the cell), resend rule including timeout (done: groups in the programs; rows in the maps)
- [x] T021 [P] [US4] E15 groups: C16 retry ordering and attempt count, C22 items (a)-(f), C30 rule, run-varying fields timing only (endpoint and canary counts, `payload_categories`, C22 counters exact) (done: groups in the programs; rows in the maps)
- [x] T022 [P] [US4] E26 groups: differing content files per entry (path, kind, offset, pair, entry, stage, lineage), positive control, impure and undetected controls; assert no test invokes `--mode registered` (done: groups in the programs; rows in the maps)
- [x] T023 [US4] FR-014 (condition 5): old vs new on the same inputs per entry into `specs/981-.../evidence/condition5.md` (done 2026-12-08: research.r7_equiv_e10/e60/e14/e15/e26 passed (124, 34, 39, 35 and 51 checks) and each failing-verdict guard failed as required; plus the same-input mutation run; evidence/condition5.md, commit 2dbd40e32)

## Phase 6: User Story 3 - residual Python (Priority: P2)

- [x] T024 [P] [US3] Write `tests/r6/e10/residual_e10.py`, `e60`, `e14`, `e15`, `e26` from the MG-975 template with exactly the R-* rows of contracts/residual-dispositions.md (E15 runner rows R13; E26 rows when no test-mode surface exists) (done 2026-12-08: contracts/residual-dispositions.md "Decisions at T024, T025 and T035" names the C++ check of every R-* row; added E60-A08, E60-A09, E14-A07 with hand-written values; residual_e15.py's docstring names its R13 rows; all 31 baseline sites have a `site ... unneeded` line) (lead decision 2026-12-08: only tests/r6/e15/residual_e15.py; the other R-* rows are C++ describe or surface checks; E26 has a test-mode surface (T006), so its "no test-mode surface" rows do not apply and no residual_e26.py is written; E26 CONTROL keeps the old self-referential check, no value taken from the C++ side)
- [x] T025 [US3] Wire each residual into its program as a subprocess step and add the U-* rows to each map (done 2026-12-08: residual_e15.py runs as E15-RES in tests/r6/e15/test_e15.cpp; the U-* rows are the `site ... unneeded` lines of the five maps) (lead decision 2026-12-08: the other four entries have no residual file to wire, per T024)
- [x] T026 [US3] Run `governance.r7_residual_python`; record the five entries as converted and one planted literal-assignment residual reported (done 2026-12-08: governance.r7_residual_python: OK checks=4 converted=34 pending=0; all five entries counted as converted with every baseline site named or unneeded; the planted self-test residual (RS-002) is reported; evidence/residual-python.txt, commit becfd6e67)

## Phase 7: Polish and proof

- [x] T027 Mutation cases (every old planted case, one inverted condition per group, O10 and condition-10 cases) in `specs/981-.../evidence/mutation-cases.txt`; run the MG-966 driver; `mutation run: OK cases=<n>` and log (done 2026-12-08: evidence/mutation.log: mutation run: OK entries=5 cases=80 (e10 18, e60 13, e14 22, e15 13, e26 14; every baseline passes and every mutation fails on both sides); E26's old side runs with --studio-core through the new optional old-args directive of tests/r6/r7/entry_mutation_run.cmake (687b4559d); groups without a case are named in evidence/mutation-cases.txt (amendments/002.md section 5); commit 2682b2fb0)
- [x] T028 `map-lint` per entry; no row dropped or merged (done: evidence/test_eNN.assertion-map.md per entry, map-lint OK)
- [x] T029 `props-after.txt` and `props-compare`: only the declared FAIL expression differs; `ctest -N` diff shows no name change (done 2026-12-08: evidence/props-after.txt, evidence/props-compare.log: only the declared FAIL_REGULAR_EXPRESSION of research.r6_e15)
- [x] T030 Delete each `tests/r6/eNN/test_eNN.py` only in the commit that adds its replacement with map, mutation log lines and property comparison (done 2026-12-08: tests/r6/e10/test_e10.py deleted in the commit of its mutation proof (2682b2fb0) with props-compare OK (evidence/props-compare.txt); e60, e14, e15 and e26 kept because their r7_equiv harnesses import them (amendments/002.md section 4, evidence/kept-old-files.md))
- [x] T031 Registration freeze and FR-018: `freeze --check` OK; empty diffs for `scripts/experiments/frozen.json`, its pinned files (including `scripts/experiments/e60/cases.json`), the deviation-log registration rows (including the E15 C22 row) and `src include tools` (`evidence/freeze.txt`) (done 2026-12-08: mg_evidence freeze check: frozen: OK; git diff against main of frozen.json, its pins (incl. scripts/experiments/e60/cases.json), the registry, the deviation logs and src include tools is empty; evidence/freeze.txt, commit 7a1f3ed3c)
- [x] T032 Run SC-001, report the fixture-fed run time per entry (SC-007), merge main once, run the full Release ctest once through the build token; if E15 alone exceeds 1.5 h of work, move it to a follow-up ID and land the other four (spec Estimate) (done 2026-12-08: SC-001 passed (research.r6_e10/e60/e14/e15/e26 and governance.r7_residual_python); fixture-fed run times e10 29.9 s, e60 8.9 s, e14 10.7 s, e15 45.3 s (its dry-run shards research.r6_e15_entry_1..4 about 1240 s each, all passed, no stack overflow), e26 4.3 s; main merged once (fca351141); the full Release ctest is replaced by the targeted run of cycle-time rule 2 (amendments/002.md section 2): 393 of 393 passed (evidence/final-tests.txt, evidence/targeted-tests.txt). E15 stays in this feature (well under 1.5 h))

## Dependencies

- Phase 1 -> Phase 2 -> Phases 3-6 -> Phase 7; MG-980 lands first in the group.
- T008-T011 parallel (different entry folders); T012 after T011 only for token scheduling (E15 is the slowest).
- Per entry: Phase 3 task before its Phase 4/5 tasks; T024-T025 after the program exists; T030 last per entry.

## Parallel example

```text
T008 (E14) | T009 (E60) | T010 (E10) | T011 (E26)   then T012 (E15)
```

## Implementation strategy

MVP: E14 and E60 (fixture-only analysis). Then E10, E26 (after T006 settles the surface) and E15 last. Commit after every
logical unit; never leave a merge open.

## Phase 8: Convergence

- [x] T033 Record the lead decision (b) of 2026-12-08 (reversible) in specs/981-mg-981-convert-entry-tests-e10-e60-e14-e15-e26/amendments/001.md: research.r6_e15_entry_1..4 and research.r7_equiv_e15 are windows_only (tests/windows_only.cmake, Windows TCP/UDP owner-table poller; mg_evidence_poll is not_supported elsewhere), residual_e15.py skips off Windows and E15-015 reads the PE import table only on Windows; no lsof port, per FR-001 and the platform rule (contradicts) (done: amendments/001.md)

## Phase 9: Convergence

- [x] T034 Add the fake-studio stub rows (e10 56, e60 41, e14 62, e15 225 and 235) to the maps so rows equal the MG-966 site count (evidence/map-coverage.md) (done 2026-12-08: rows E10-056, E60-041, E14-062, E15-225, E15-235 retired as `kRetired` in the programs; e26 line 73 shares E26-001; rows e10 29, e60 24, e14 36, e15 39, e26 22, headers raised; evidence/map-coverage.md T034 table; map-lint reruns in the post-merge combined gate round, owner 2026-12-08)
- [x] T035 Strengthen or justify residual_e15.py's start-failure match (`powershell.exe` only, old: the argv prefix) and record the e14 EXPECTED and e60 95 kinds as in evidence/rescan.md (done 2026-12-08: FailingStarts matches `cmd[:4] == RX.bound_command(0)[:4]` as the old test did; contracts/residual-dispositions.md: e60 S 93 and e14 EXPECTED recorded as U-fixture, E60-A09 added for the root-dry case set)
- [x] T036 Name the E15 residual-poller, residual-retry and dry-run assertion groups' inversion in evidence/mutation-cases.txt (old side only expressible; new side needs a residual or dry-run mutation hook) per the T2 mutation rule (done 2026-12-08: residual_e15.py check ids with a test-only `--mutate`, passed on by test_e15.cpp from `--residual-mutate`; cases residual-poller-inv-1 (old 120, P-quiet) and residual-retry-inv-1 (old 170, R-raise) in evidence/test_e15.mutations.txt; dry-run inversion named (old 406 against E15-D04)) (lead decision 2026-12-08: no hook in test_e15_dry_run.cpp, the runner's old side has no studio binaries so a dry-run pair cannot fail on the old side; the cases run in the post-merge combined gate round, owner 2026-12-08)
