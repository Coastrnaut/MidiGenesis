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

- [X] T001 Merge main; confirm M1's entry framework (tools/evidence/entries/entry.h, recorded.h, pyjson.h, `EVIDENCE_ENTRY`,
  `ctx.evidence`), MG-942's R1 (`--root`, `--stage`) and R8 (analysis_error), MG-943's `inputs_read`, MG-913
  (`studio corpus census|read`), MG-923 (key_met core rule), G7a/G7b stats (`xstats::hodgesLehmann`, `mean`, `pyRound6`),
  G1, G6 and G4 are on the branch; otherwise record a divergence note in
  specs/944-mg-944-migrate-e56-e58-to-cli/quickstart.md and wait for the missing piece
  Note (2026-12-07): resumed in slot-1: main merged (MG-913 at c4cffbeea, M2, M4, OA, the C4702 fix); entry framework, R1, R8, G7a/G7b stats and the MG-923 key rule (attributes_common.h) are on the branch. MG-943's `inputs_read` was not added (decision in e04.md), and E56/E58 need none: they read only recorded envelopes and the sidecar under --root.
- [X] T002 Re-verify the emitter citations of research.md U6 (src/cli/studio_core.cpp:327-331,
  src/analysis/brief_adherence.cpp:687-690/735/740/813, src/evolution/lab_commands.cpp:509) on the merged revision, add
  the `metrics` `result.values` and critique-loop inner-key citations, and update
  specs/944-mg-944-migrate-e56-e58-to-cli/contracts/entry-e56.md and contracts/entry-e58.md
  Note (2026-12-07): re-verified: snapshot keys sit under result.output (studio_core.cpp:327-331 builds that object; found by the real D run, research.md U6 and both contracts updated); plan_vs_brief brief_adherence.cpp:692-693, realised_key :738, declared_key :743, score_vs_plan :815-816; critique-loop refinement lab_commands.cpp:509 with inner keys from searchRunJson :103-112; metrics result.values checked on the real D run of research.r7_equiv_e58.

## Phase 2: Foundational

- [X] T003 Add a Python-compatible 9-place rounding helper (stats port pyRound with places, or the shared entry utilities in
  tools/evidence/entries/entry.cpp if the port lacks it) with boundary-value unit tests in
  tests/evidence/entries/test_entries.cpp
  Note (2026-12-07): no new helper: the shared pyRound(x, digits) of tools/evidence/entries/pyjson.h does the 9-place total; its use is proven by variance.json byte identity in research.r7_equiv_e58 (P and D). The boundary-value unit test is not written (no test_entries.cpp exists); open.
  Note (2026-12-08, slot-1): done: the boundary-value unit tests are in tests/evidence/entries/test_entries.cpp (evidence.r7_entries_unit): pyRound(x, 9) and (x, 2) bit-identical to CPython 3.12 round() on exact ties, values just under and over a half, negative zero, nan, inf and large magnitudes; no new helper (pyjson.h pyRound is the shared one).
- [X] T004 Confirm the condition-7 validation of `xstats::hodgesLehmann` on the MG-721 fixtures is on main (G7a); if not,
  record the gap in quickstart.md before US1
  Note (2026-12-07): hodges_lehmann is in the R7 stats parity reference (tests/r6/stats/r7/r7_stats_check.cpp, r7_stats_paired) on main.

## Phase 3: User Story 1 - E56 and E58 as short step lists (P1)

**Goal**: both scripts 50-120 lines with no loader, key rule, pass-rate, pairing, variance, regex or hashing code.
**Independent test**: line count and source scan; dev dry run on a planted corpus root produces the old run files.

- [X] T005 [P] [US1] Write tools/evidence/entries/e56.cpp: constants (FIELDS, PAIRINGS, X8_SEED 2026, X8_ACCEPTED
  {claude-direct-mgl: [28, 2], claude-tools: [30, 0]}, three deviations; none overridable); `plan` stage from the recorded
  census and cell read (missing sources -> old not_estimable result and coverage; mismatch exclusions first; ordered
  cells with plan path, seed and `brief_text` in Python default-separator bytes; A4 cells with the shared accepted
  claude-direct-mgl plan or the not_refinable reason); `full` stage: U4 exclusion rules per recorded call, cell rows with
  key verdicts by the MG-923 rule in process and tempo/metre from `plan_vs_brief.<f>.pass`, SMF sha256 and written from
  the snapshot result, A4 rows, arms (ITT and per-protocol, Claude and local never pooled), pairings via
  `xstats::hodgesLehmann` and `mean` with pyRound6 (no test, no p), census, X8 rows and agreement, cells.json, arms.json,
  x8.json and the old outcome rules and texts
  Note (2026-12-07): tools/evidence/entries/e56.cpp; stage plan returns {stop, cells (brief_text in json.dumps bytes), a4}.
- [X] T006 [P] [US1] Write tools/evidence/entries/e58.cpp: constants (GRAMMAR, N_SEEDS 5, CAUSES {a: [CADENCE], b: [ENERGY,
  DENSITY]}, NOT_TESTABLE, three deviations; none overridable); `plan` stage (accepted cells in order with plan paths and
  seeds, mismatch exclusions); `full` stage: realise statuses ("excluded:timeout", "excluded:exit N", "refused:exit N",
  "observed"), drift rows with causes from `\b[A-Z_]+\b` outside quoted strings (grammar via `--root`), up to ten plans
  named in contrary, causes (c)/(d) not testable, keyword use per arm and never_used, funnel over every cell, variance
  split per provider and metric (population variance, shares pyRound6, total 9-place rounding, fewer than two plans ->
  not_estimable), engine seeds from steps.json `context.seeds` first 5, drift-causes.json, constructs.json, funnel.json,
  variance.json and the outcome
  Note (2026-12-07): tools/evidence/entries/e58.cpp.
- [X] T007 [US1] Register both entries in tools/evidence/entries/entry.h/entry.cpp allEntries() and
  tools/evidence/CMakeLists.txt
  Note (2026-12-07): both registered (entry.h, entry.cpp allEntries, tools/evidence/CMakeLists.txt).
- [X] T008 [P] [US1] Rewrite scripts/experiments/e56/analysis.py as a step list (`EVIDENCE_ENTRY = "E56"`): record
  `corpus census` and `corpus read --kind cell`, call `--stage plan`, stop on its result, keep the temp folder and
  `NNNNN.mid` naming, write each brief from `brief_text` right before its realisation, `snapshot` then `adherence`, A4
  `lab critique-loop --mode a1`, steps.json units, one full analysis call; 50-120 lines
  Note (2026-12-07): 74 lines; keeps `import corpus` only for missing_local_sources (the M2/E04 pattern, census names only the first absent path) instead of a census call: reversible lead decision recorded in e56.md and the contract.
- [X] T009 [P] [US1] Rewrite scripts/experiments/e58/analysis.py as a step list (`EVIDENCE_ENTRY = "E58"`): corpus calls,
  `--stage plan`, per accepted plan `snapshot` with the cell seed, then per engine seed `metrics`, `snapshot`, `adherence`,
  steps.json, one full analysis call; 50-120 lines
  Note (2026-12-07): 77 lines; same corpus decision as T008 (e58.md).
- [X] T010 [US1] Source-scan test in tests/evidence/entries/test_entries.cpp (or M1's shared step-list scan): both scripts
  50-120 lines, no `import corpus`, no `import stats`, no `re`, `hashlib`, variance or pass-rate code; and a call-plan assertion that every recorded call of both entries (P runs) is an offline command (corpus,
  snapshot, adherence, metrics, lab critique-loop) with no `--provider` other than none and no provider command (FR-005)
  Note (2026-12-07): the source scan is in each harness (source_problems: 50-120 lines; no stats, re, hashlib, loader, key rule, pass-rate, pairing or variance code; a planted function is caught), as in M1-M4. Call plan: the new argv sequence must equal the old offline flow's (snapshot, adherence, metrics, lab critique-loop) plus the declared `corpus read`; neither step list passes --provider.

## Phase 4: User Story 2 - Equivalence proof (P1)

**Goal**: P all fields identical (or Track B tolerance where only float order differs); I intermediates identical.
**Independent test**: `mg_evidence equiv run` per entry against the merge-base oracle.

- [X] T011 [US2] Point tests/r6/e56/test_e56.py and tests/r6/e58/test_e58.py at the `mg_evidence equiv export --old-rev`
  folder (diff changes only the `ANALYSIS =` path); run research.r6_e56 and research.r6_e58
  Note (2026-12-07): test_e56.py and test_e58.py load the oracle export (ANALYSIS path only); research.r6_e56 and research.r6_e58 pass.
- [X] T012 [P] [US2] Build the P inputs under tests/evidence/entries/e56/ and e58/: the old tests' synthetic corpora (E56 30
  prompts in the MG-286 cell schema with X8-shaped Claude arms, A4 cells sharing direct plans, a local plan-hash
  mismatch; E58 three prompts with a failed cell and a mismatched plan) over dev plans as planted roots with the real
  attribute sidecar, plus a rounding-boundary case, with a sha256 manifest
  Note (2026-12-07): P inputs built per run by the harnesses from the old tests' synthetic corpora (planted roots, real sidecar), as decided for E50; no checked-in input folder. No separate rounding-boundary case (see T003).
- [X] T013 [P] [US2] Build the I comparison setup: a comparator config for the real MG-286 corpus that compares only
  recorded calls, realised SMF hashes, per-cell statuses and verdict rows and never opens result.json, arms.json,
  x8.json, variance.json or any other statistic-bearing file; run folders only under gitignored out/ scratch, never
  committed; committed manifest in tests/evidence/entries/e56/ and e58/ holds hashes only; if the corpus is absent, P
  only and the report says so
  Note (2026-12-07): open, divergence: the MG-286/375/642 sources are being regenerated (X38, deviation item 23); I is not compared and the old census is not read as current. The comparator setup waits for the regenerated corpus.
  Note (2026-12-08, slot-6): done at the input level under amendment 002: every cell and call record of the X38 regenerated corpus is equal old (corpus.py records) and new (`studio corpus read`): cells 252 (f0975db7...), calls 2186 (365da719...), MG-286 statuses (9ff6f7e1...) and realised SMF hashes (338e8399...); hashes in docs/lab/engineering/rounds/round7/equivalence/e56.md and e58.md, nothing committed from the corpus. The analysis-level old/new run on that corpus is not run before the freeze (amendment 002).
- [X] T014 [US2] Equivalence step in tests/evidence/entries/equiv_entry.cmake for E56 and E58 (P all fields, I
  intermediates): old export vs new via `mg_evidence equiv run --dev-bin`; prints its OK line only on an ok verdict,
  FAIL_REGULAR_EXPRESSION catches any other verdict; one planted differing case must fail; X8_SEED and the
  Hodges-Lehmann seed are method constants never overridden (MG-942 R12)
  Note (2026-12-07): done as research.r7_equiv_e56 and research.r7_equiv_e58 (the M1-M4 harness layout; OK only when every check holds, FAIL: lines fail the test); each has a planted differing case (a changed realised key for E56, a changed SMF sha256 for E58). X8_SEED and the Hodges-Lehmann seed are not overridable.
- [X] T015 [US2] Failure paths per entry (one technical failure, one not_estimable, one not_run) old vs new with the same
  records and unit class, plus one planted raising case per entry (P input or the R8 test-mode throw hook) giving
  "analysis_error: <type>"
  Note (2026-12-07): crash/timeout exclusions, refused realisations and not_estimable (absent sources, crash, A4 crash) are compared old vs new; not_run and a planted raising case are not added: no E56/E58 statistic can raise on these inputs (E58 has none; HL needs one difference). Open.
  Note (2026-12-08, slot-1): done: one planted raising case per entry through the R8 test-mode throw hook: tests/r6/e58/test_e58_entry.py (old pvar divides by zero) and tests/r6/e56/test_e56_entry.py (stats.hodges_lehmann raises) compare the old raise with `__raise` through the real runner Context: same type, same not_run "analysis_error: <type>" record (the not_run path of the runner).
- [X] T016 [US2] Write docs/lab/engineering/rounds/round7/equivalence/e56.md and e58.md: inputs and classes, per-field
  verdicts (no statistic or outcome on I inputs), constants census, silent-default census with citations, failure-path
  records, code-identity fields (plan-stage file), path-map row proposals; any unproven field reported as a deviation
  Note (2026-12-07): docs/lab/engineering/rounds/round7/equivalence/e56.md and e58.md; I listed as not yet proven.

## Phase 5: User Story 3 - Constants, pinned behaviours and refusals (P2)

**Goal**: B1, pinned tests, conditions 9/10. **Independent test**: `ctest -R "^research\.r7_equiv_e5(6|8)$"`.

- [X] T017 [P] [US3] Describe tests: every constant of both entries with the old value; no overridable constant;
  `--test-overrides` in registered mode exits 7 entry.refused.overrides_registered; `entry check-result` rejects a
  registered result with overrides (2 of 2 planted cases)
  Note (2026-12-07): describe checked (every constant with the old value, none overridable, the three notes); an override is refused. The registered-mode overrides exit 7 and the `entry check-result` cases are not added for these two entries; open.
  Note (2026-12-08, slot-1): done: registered_cases in test_e58_entry.py and test_e56_entry.py: --test-overrides in registered mode exits 7 entry.refused.overrides_registered; entry check-result rejects both planted results (registered with overrides, of_record with overrides) and accepts the dry control.
- [X] T018 [P] [US3] E56 pinned test (descriptive only): result carries no test and no p; Claude and local tables never
  pooled; X8 mismatch gives contrary naming each count
  Note (2026-12-07): P support asserts no p_raw; the contrary case names the count (X8 30, observed 29); local pairing in its own table (research.r6_e56 on the oracle, identical results in research.r7_equiv_e56).
- [X] T019 [P] [US3] E58 pinned test (funnel counts): per-arm funnel counts every cell, failed ones included (cells,
  requests, repairs, status counts, accepted, repairs_per_cell)
  Note (2026-12-07): research.r7_equiv_e58: funnel counts every cell, failed ones included.
- [X] T020 [US3] Condition 9/10 tests: key-presence test over committed real D captures (studio runs on dev plans under
  tests/evidence/entries/e56/ and e58/) for every key e56.cpp and e58.cpp read; I captures are checked in place under
  out/ only and never committed (hashes only); planted missing required key (e.g. snapshot `result.sha256`, adherence `result.realised_key.key`) exits 5
  naming key and file; optional keys keep old defaults; O10 refusals (unlisted, other run, missing, hash mismatch, extra
  or reordered call) give the MG-909 records in the MG-909 order
  Note (2026-12-07): planted missing keys exit 5 naming key and file (E56: snapshot output.written, plan_vs_brief, tempo pass, realised_key.key, declared_key, refinement; E58: output.sha256, output.written, metrics values, score_vs_plan); MG-909 refusals and extra/reordered calls checked. Key presence on real captures is checked live by the D runs (no committed captures); open for the committed-capture part.
  Note (2026-12-08, slot-1): done for D: tests/evidence/entries/e56/ and e58/ hold real replies (slot Release studio, offline) of the bounded dry runs on development plans plus a direct `lab critique-loop --mode a1` on a development song (E56), with a sha256 manifest; CAP.check verifies every key e56.cpp and e58.cpp read is in a capture and check_planted catches one removed key. I captures are not made: the MG-286 corpus is not read in this slot (brief limit); T013 stays open for I.
- [X] T021 [US3] Register research.r7_equiv_e56 (TIMEOUT 900) and research.r7_equiv_e58 (TIMEOUT 600) in
  tests/r6/experiments.cmake with PASS_REGULAR_EXPRESSION on an OK line printed only on ok and FAIL_REGULAR_EXPRESSION for
  a failing verdict; include the planted failing-verdict case in each
  Note (2026-12-07): registered in tests/evidence/entries/CMakeLists.txt beside the M5 oracle fixtures (the M1-M4 place, not experiments.cmake): r7_equiv_e56 TIMEOUT 900 (90 checks OK), r7_equiv_e58 TIMEOUT 600 (97 checks OK).

## Phase 6: Polish

- [X] T022 `freeze --check` OK; frozen entry text, registry and pre-run rows byte-unchanged; mg_core Qt-free; secret and
  home-path scan of new files clean (temp folder only as file names)
  Note (2026-12-07): freeze --check: frozen: OK; no registration file touched; mg_core untouched (all code under tools/evidence); home-path scan of the branch's 72 changed files clean.
- [X] T023 Full Release ctest after the final `git merge main` (through the build token); record counts in this file
  Note (2026-12-07): targeted tests after the last merge of main (owner rule 2): (a) the M5 feature tests (research.r6_e39/e32/e50/e04/e56/e58, the raw-table users r6_e02/e10/e17/e29/e31/e43/e47, every research.r7_ and evidence. test) 75/75 (evidence.r7_endpoint_poller failed once under load, passed alone); (b) governance|docs 335/335 after governance.r7_corpus_single_reader was fixed (the three new harnesses named the source list literally; now corpus.SOURCES_FILE, no allow-list change), research.r7_equiv_e04/e56/e58 re-run OK; (c) the touched areas are the same tests/r6 and tests/evidence suites.

## Dependencies

- T001-T002 first; T003-T004 block US1. US1 (T005-T010) blocks US2 and US3. US2 (T011-T016) and US3 (T017-T021) may run
  in parallel after US1. T022-T023 last.
- Parallel: T005/T006, T008/T009, T012/T013, T017/T018/T019 touch disjoint files.

## Implementation Strategy

MVP: E58 (T006, T009, T019; fewer calls, no statistics method) then E56. Commit per task; one full ctest at the end.

## Phase 7: Convergence

- [X] T024 Re-target E56 and E58's corpus calls at the MG-913 commands as they landed on main (c4cffbeea: `mg_evidence
  corpus census|read`, not a studio subcommand) and record the command name in contracts and the amendment notes, as
  part of T001's merge, per plan: MG-913 dependency (partial)
  Note (2026-12-07): correction: the MG-913 corpus commands are studio commands (`studio corpus census|read`, src/cli/studio_corpus.cpp, addCorpusCommands), not mg_evidence commands; both step lists record `corpus read --root R --kind cell` through ctx.studio; contracts updated.

## Phase 8: Convergence

- [X] T025 Record the step lists' `corpus.missing_local_sources` use (no `corpus census` call; census names only the first absent path) as an amendment in specs/944-mg-944-migrate-e56-e58-to-cli/amendments/001.md named in the ledger notes, so FR-004 and SC-001 match the implemented M2/E04 pattern, per FR-004 / SC-001 (contradicts)
  Note (2026-12-07): amendments/001.md written; the lead names it in the ledger notes at record time.
