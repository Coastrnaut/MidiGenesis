---

description: "Task list for MG-944 (E56 and E58 migration to the CLI with their equivalence proofs)"

---

# Tasks: Migrate E56 recorded-arm re-analysis and E58 recorded-plan drift to the CLI with their equivalence proofs

**Input**: Design documents from `specs/944-mg-944-migrate-e56-e58-to-cli/`
**Prerequisites**: plan.md, spec.md, research.md (U1-U8), data-model.md, contracts/entry-e56.md, contracts/entry-e58.md

**Tests**: required by the spec (FR-009, FR-010, FR-015, SC-003, SC-005, SC-006): pinned, failure-path, refusal,
failing-verdict, key-presence and equivalence tests.

Rules for every task: builds and ctest only through the build token at below-normal priority (`-j 8`); never
`--bin-root`, never registered entries on registered inputs, never out/r6-holdout, its backup or the sealed briefs
(prune out/r6-holdout before any find/grep under out/ or the repository root); zero provider or paid calls; no statistic
or outcome on I inputs in any report; no attribution lines or home paths in committed files; commit after each task.

## Phase 1: Setup

- [ ] T001 Merge main; confirm M1's entry framework (tools/evidence/entries/entry.h, recorded.h, pyjson.h, `EVIDENCE_ENTRY`,
  `ctx.evidence`), MG-942's R1 (`--root`, `--stage`) and R8 (analysis_error), MG-943's `inputs_read`, MG-913
  (`studio corpus census|read`), MG-923 (key_met core rule), G7a/G7b stats (`xstats::hodgesLehmann`, `mean`, `pyRound6`),
  G1, G6 and G4 are on the branch; otherwise record a divergence note in
  specs/944-mg-944-migrate-e56-e58-to-cli/quickstart.md and wait for the missing piece
  Note (2026-12-07): parked, open: MG-913 was not on main when the group started (it reached main at c4cffbeea later); see quickstart.md "Implementation record".
- [ ] T002 Re-verify the emitter citations of research.md U6 (src/cli/studio_core.cpp:327-331,
  src/analysis/brief_adherence.cpp:687-690/735/740/813, src/evolution/lab_commands.cpp:509) on the merged revision, add
  the `metrics` `result.values` and critique-loop inner-key citations, and update
  specs/944-mg-944-migrate-e56-e58-to-cli/contracts/entry-e56.md and contracts/entry-e58.md

## Phase 2: Foundational

- [ ] T003 Add a Python-compatible 9-place rounding helper (stats port pyRound with places, or the shared entry utilities in
  tools/evidence/entries/entry.cpp if the port lacks it) with boundary-value unit tests in
  tests/evidence/entries/test_entries.cpp
- [ ] T004 Confirm the condition-7 validation of `xstats::hodgesLehmann` on the MG-721 fixtures is on main (G7a); if not,
  record the gap in quickstart.md before US1

## Phase 3: User Story 1 - E56 and E58 as short step lists (P1)

**Goal**: both scripts 50-120 lines with no loader, key rule, pass-rate, pairing, variance, regex or hashing code.
**Independent test**: line count and source scan; dev dry run on a planted corpus root produces the old run files.

- [ ] T005 [P] [US1] Write tools/evidence/entries/e56.cpp: constants (FIELDS, PAIRINGS, X8_SEED 2026, X8_ACCEPTED
  {claude-direct-mgl: [28, 2], claude-tools: [30, 0]}, three deviations; none overridable); `plan` stage from the recorded
  census and cell read (missing sources -> old not_estimable result and coverage; mismatch exclusions first; ordered
  cells with plan path, seed and `brief_text` in Python default-separator bytes; A4 cells with the shared accepted
  claude-direct-mgl plan or the not_refinable reason); `full` stage: U4 exclusion rules per recorded call, cell rows with
  key verdicts by the MG-923 rule in process and tempo/metre from `plan_vs_brief.<f>.pass`, SMF sha256 and written from
  the snapshot result, A4 rows, arms (ITT and per-protocol, Claude and local never pooled), pairings via
  `xstats::hodgesLehmann` and `mean` with pyRound6 (no test, no p), census, X8 rows and agreement, cells.json, arms.json,
  x8.json and the old outcome rules and texts
- [ ] T006 [P] [US1] Write tools/evidence/entries/e58.cpp: constants (GRAMMAR, N_SEEDS 5, CAUSES {a: [CADENCE], b: [ENERGY,
  DENSITY]}, NOT_TESTABLE, three deviations; none overridable); `plan` stage (accepted cells in order with plan paths and
  seeds, mismatch exclusions); `full` stage: realise statuses ("excluded:timeout", "excluded:exit N", "refused:exit N",
  "observed"), drift rows with causes from `\b[A-Z_]+\b` outside quoted strings (grammar via `--root`), up to ten plans
  named in contrary, causes (c)/(d) not testable, keyword use per arm and never_used, funnel over every cell, variance
  split per provider and metric (population variance, shares pyRound6, total 9-place rounding, fewer than two plans ->
  not_estimable), engine seeds from steps.json `context.seeds` first 5, drift-causes.json, constructs.json, funnel.json,
  variance.json and the outcome
- [ ] T007 [US1] Register both entries in tools/evidence/entries/entry.h/entry.cpp allEntries() and
  tools/evidence/CMakeLists.txt
- [ ] T008 [P] [US1] Rewrite scripts/experiments/e56/analysis.py as a step list (`EVIDENCE_ENTRY = "E56"`): record
  `corpus census` and `corpus read --kind cell`, call `--stage plan`, stop on its result, keep the temp folder and
  `NNNNN.mid` naming, write each brief from `brief_text` right before its realisation, `snapshot` then `adherence`, A4
  `lab critique-loop --mode a1`, steps.json units, one full analysis call; 50-120 lines
- [ ] T009 [P] [US1] Rewrite scripts/experiments/e58/analysis.py as a step list (`EVIDENCE_ENTRY = "E58"`): corpus calls,
  `--stage plan`, per accepted plan `snapshot` with the cell seed, then per engine seed `metrics`, `snapshot`, `adherence`,
  steps.json, one full analysis call; 50-120 lines
- [ ] T010 [US1] Source-scan test in tests/evidence/entries/test_entries.cpp (or M1's shared step-list scan): both scripts
  50-120 lines, no `import corpus`, no `import stats`, no `re`, `hashlib`, variance or pass-rate code; and a call-plan assertion that every recorded call of both entries (P runs) is an offline command (corpus,
  snapshot, adherence, metrics, lab critique-loop) with no `--provider` other than none and no provider command (FR-005)

## Phase 4: User Story 2 - Equivalence proof (P1)

**Goal**: P all fields identical (or Track B tolerance where only float order differs); I intermediates identical.
**Independent test**: `mg_evidence equiv run` per entry against the merge-base oracle.

- [ ] T011 [US2] Point tests/r6/e56/test_e56.py and tests/r6/e58/test_e58.py at the `mg_evidence equiv export --old-rev`
  folder (diff changes only the `ANALYSIS =` path); run research.r6_e56 and research.r6_e58
- [ ] T012 [P] [US2] Build the P inputs under tests/evidence/entries/e56/ and e58/: the old tests' synthetic corpora (E56 30
  prompts in the MG-286 cell schema with X8-shaped Claude arms, A4 cells sharing direct plans, a local plan-hash
  mismatch; E58 three prompts with a failed cell and a mismatched plan) over dev plans as planted roots with the real
  attribute sidecar, plus a rounding-boundary case, with a sha256 manifest
- [ ] T013 [P] [US2] Build the I comparison setup: a comparator config for the real MG-286 corpus that compares only
  recorded calls, realised SMF hashes, per-cell statuses and verdict rows and never opens result.json, arms.json,
  x8.json, variance.json or any other statistic-bearing file; run folders only under gitignored out/ scratch, never
  committed; committed manifest in tests/evidence/entries/e56/ and e58/ holds hashes only; if the corpus is absent, P
  only and the report says so
- [ ] T014 [US2] Equivalence step in tests/evidence/entries/equiv_entry.cmake for E56 and E58 (P all fields, I
  intermediates): old export vs new via `mg_evidence equiv run --dev-bin`; prints its OK line only on an ok verdict,
  FAIL_REGULAR_EXPRESSION catches any other verdict; one planted differing case must fail; X8_SEED and the
  Hodges-Lehmann seed are method constants never overridden (MG-942 R12)
- [ ] T015 [US2] Failure paths per entry (one technical failure, one not_estimable, one not_run) old vs new with the same
  records and unit class, plus one planted raising case per entry (P input or the R8 test-mode throw hook) giving
  "analysis_error: <type>"
- [ ] T016 [US2] Write docs/lab/engineering/rounds/round7/equivalence/e56.md and e58.md: inputs and classes, per-field
  verdicts (no statistic or outcome on I inputs), constants census, silent-default census with citations, failure-path
  records, code-identity fields (plan-stage file), path-map row proposals; any unproven field reported as a deviation

## Phase 5: User Story 3 - Constants, pinned behaviours and refusals (P2)

**Goal**: B1, pinned tests, conditions 9/10. **Independent test**: `ctest -R "^research\.r7_equiv_e5(6|8)$"`.

- [ ] T017 [P] [US3] Describe tests: every constant of both entries with the old value; no overridable constant;
  `--test-overrides` in registered mode exits 7 entry.refused.overrides_registered; `entry check-result` rejects a
  registered result with overrides (2 of 2 planted cases)
- [ ] T018 [P] [US3] E56 pinned test (descriptive only): result carries no test and no p; Claude and local tables never
  pooled; X8 mismatch gives contrary naming each count
- [ ] T019 [P] [US3] E58 pinned test (funnel counts): per-arm funnel counts every cell, failed ones included (cells,
  requests, repairs, status counts, accepted, repairs_per_cell)
- [ ] T020 [US3] Condition 9/10 tests: key-presence test over committed real D captures (studio runs on dev plans under
  tests/evidence/entries/e56/ and e58/) for every key e56.cpp and e58.cpp read; I captures are checked in place under
  out/ only and never committed (hashes only); planted missing required key (e.g. snapshot `result.sha256`, adherence `result.realised_key.key`) exits 5
  naming key and file; optional keys keep old defaults; O10 refusals (unlisted, other run, missing, hash mismatch, extra
  or reordered call) give the MG-909 records in the MG-909 order
- [ ] T021 [US3] Register research.r7_equiv_e56 (TIMEOUT 900) and research.r7_equiv_e58 (TIMEOUT 600) in
  tests/r6/experiments.cmake with PASS_REGULAR_EXPRESSION on an OK line printed only on ok and FAIL_REGULAR_EXPRESSION for
  a failing verdict; include the planted failing-verdict case in each

## Phase 6: Polish

- [ ] T022 `freeze --check` OK; frozen entry text, registry and pre-run rows byte-unchanged; mg_core Qt-free; secret and
  home-path scan of new files clean (temp folder only as file names)
- [ ] T023 Full Release ctest after the final `git merge main` (through the build token); record counts in this file

## Dependencies

- T001-T002 first; T003-T004 block US1. US1 (T005-T010) blocks US2 and US3. US2 (T011-T016) and US3 (T017-T021) may run
  in parallel after US1. T022-T023 last.
- Parallel: T005/T006, T008/T009, T012/T013, T017/T018/T019 touch disjoint files.

## Implementation Strategy

MVP: E58 (T006, T009, T019; fewer calls, no statistics method) then E56. Commit per task; one full ctest at the end.

## Phase 7: Convergence

- [ ] T024 Re-target E56 and E58's corpus calls at the MG-913 commands as they landed on main (c4cffbeea: `mg_evidence
  corpus census|read`, not a studio subcommand) and record the command name in contracts and the amendment notes, as
  part of T001's merge, per plan: MG-913 dependency (partial)
