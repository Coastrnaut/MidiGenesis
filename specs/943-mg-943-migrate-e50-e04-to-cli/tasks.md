---

description: "Task list for MG-943 (E50 and E04 migration to the CLI with their equivalence proofs)"

---

# Tasks: Migrate E50 diagnostic fix effectiveness and E04 detector calibration to the CLI with their equivalence proofs

**Input**: Design documents from `specs/943-mg-943-migrate-e50-e04-to-cli/`
**Prerequisites**: plan.md, spec.md, research.md (S1-S10), data-model.md, contracts/entry-e50.md, contracts/entry-e04.md

**Tests**: required by the spec (FR-009, FR-015, SC-005, SC-006).

Rules for every task: builds and ctest only through the build token at below-normal priority (`-j 8`); never
`--bin-root`, never registered entries on registered inputs, never the 24 R6-004 songs as equivalence inputs, never
out/r6-holdout or its backup (prune out/r6-holdout before any find/grep under out/ or the repository root); mock
provider only (0 USD, never resent); no attribution lines or home paths in committed files; commit after each task.

## Phase 1: Setup

- [ ] T001 Merge main; confirm M1's entry framework, MG-942's shared R1 (`--root`, `--stage`), R8 (analysis_error) and
  T005 (raw-table writer) are on the branch, and MG-913 (`studio corpus census|read`), G7a/G7b, G1, G6, G4 on main;
  record the oracle revision in specs/943-mg-943-migrate-e50-e04-to-cli/quickstart.md
  Note (2026-12-07): the branch starts at main 19d282eb1 (main had not moved at the start); MG-913 was not on main then, so E04 was parked; MG-913 reached main later at c4cffbeea (G6 merge), after E50 was done: E04 is unblocked for a follow-up (reversible lead decision: the group hands E04, E56 and E58 back rather than overrun the slot). Oracle revision 19d282eb1 recorded in quickstart.md.
- [ ] T002 Fill the "cited at implementation" emitter lines of research.md S7 (diagnostics list, validate diagnostics,
  fixes edits, studio help, lab detect report) in specs/943-mg-943-migrate-e50-e04-to-cli/research.md and both contracts

## Phase 2: Foundational

- [ ] T003 Add the `inputs_read` envelope list (studio-written files read from inside the run folder, with sha256;
  outside the run folder refused exit 7 `entry.refused.outside_run`) to tools/evidence/entries/entry.h/entry.cpp and
  list it in the runner manifest in scripts/experiments/run_experiment.py, unless M1 already provides it
- [ ] T004 Unit tests for T003 in tests/evidence/entries/test_entries.cpp (inside path accepted and listed, outside path
  refused)

## Phase 3: User Story 1 - E50 and E04 as short step lists (P1)

**Goal**: both scripts 50-120 lines, no logic. **Independent test**: line count, source scan, dev dry run.

- [X] T005 [P] [US1] Write tools/evidence/entries/e50.cpp: constants (contracts/entry-e50.md; MAX_CODES and RESAMPLES
  overridable), `seed` stage (S1: exit 0, example_kind "plan", non-empty example, `\xNN` unescape, body without "MGL "
  lines, candidate text, safe() names), `reachable` stage, full analysis: items from recorded validates (exit 0/4/5,
  first error code, fixes, fixed_sha256 when exactly one fix, dropped counts, timeouts excluded "validate <name>"),
  repairer pin (CRLF as LF), mined codes, items.json (short paths), item-set sha256 and check line, attempts (success =
  errors_after == 0, worse, same_as_fix), raw.json (unit code, reference B, permutation substitute, aggregation
  skipped), contrasts (cluster_mean_t, sign-test fallback with fallback_reason, cluster bootstrap 10,000), McNemar rows,
  per-code.json, rates, outcome rules and texts; cluster counts returned
  Note (2026-12-07): done; seed/reachable write the item files; S7 keys enforced when an envelope exists (old defaults otherwise).
- [ ] T006 [P] [US1] Write tools/evidence/entries/e04.cpp: constants (contracts/entry-e04.md; BRIEFS, USE_TRANSFORMS,
  LEVELS, RESAMPLES overridable; RAW_TABLE_NOT_REPRESENTABLE verbatim), `plan` stage (S4: seeds fixture, sorted genres,
  recorded corpus census/read, negative arithmetic, plan.json), full analysis: exclusions per the old call() rule,
  "no planted occurrence" and adapter-pairing exclusions, positive_result, negative flags and scores, screen flag
  (outcome "hit") and score (max_overlap or 0.0), cases.json, recall rows, recall by transform, false positives per
  source (primary and sensitivity views; source c not_estimable with the MG-286 reason), AUC rows (indexed cluster
  bootstrap, oracle mid-rank AUC), Youden calibration, primary (limit p), MDE, outcome, reason and notes; refused
  plantings excluded from the primary; related_by_construction never unrelated negatives
- [ ] T007 [US1] Register both entries in tools/evidence/entries/entry.h/entry.cpp and tools/evidence/CMakeLists.txt
  Note (2026-12-07): E50 registered (entry.cpp allEntries, tools/evidence/CMakeLists.txt); E04 open (parked).
- [X] T008 [P] [US1] Rewrite scripts/experiments/e50/analysis.py as a step list (`EVIDENCE_ENTRY = "E50"`), 50-120 lines
  Note (2026-12-07): 87 lines.
- [ ] T009 [P] [US1] Rewrite scripts/experiments/e04/analysis.py as a step list (`EVIDENCE_ENTRY = "E04"`): catalog,
  declared corpus calls, plan stage, case loop with the one occurrence check, screen reference preparation (same bytes),
  negatives, one full analysis; 50-120 lines
- [ ] T010 [US1] Source-scan test (shared M1 scan or tests/evidence/entries/test_entries.cpp): line counts, no
  `import stats`/`corpus`, no regex, hashing, selection or statistics in either script
  Note (2026-12-07): E50 part done inside research.r7_equiv_e50 (source_problems: 50-120 lines, no stats/hashlib/re/selection functions, planted function caught); E04 open.

## Phase 4: User Story 2 - Equivalence proof (P1)

- [ ] T011 [US2] Point tests/r6/e50/test_e50.py and tests/r6/e04/test_e04.py at the `--old-rev` export (load path only;
  keep tests/r6/e32/test_e32.py's E04 load path on the same export); run research.r6_e50, research.r6_e04, research.r6_e32
  Note (2026-12-07): E50 part done (research.r6_e50 on the oracle export); E04 open.
- [ ] T012 [P] [US2] E50 inputs under tests/evidence/entries/e50/: S = three dev songs as the SONGS folder of a planted
  root with the full code registry and RESAMPLES 200 (contrasts compared), plus a MAX_CODES 3 run (too-few-codes path);
  P = recordings of the old test's simulated outcomes; sha256 manifest
  Note (2026-12-07): E50 replaced by the harness (decision in quickstart.md): P = the old simulator on a dev-song planted root recorded per run as MG-909 files; S = bounded real-binary dry run (MAX_CODES 3) on three dev songs; no checked-in input folder. The full-registry S run is listed as not yet proven in e50.md.
- [ ] T013 [P] [US2] E04 inputs under tests/evidence/entries/e04/: D = real recordings on dev songs on a planted root
  (BRIEFS 2, USE_TRANSFORMS 2, LEVELS [1, 2]; D9 captures with manifest); P = recordings of the old test's simulated
  cases (all found, missed type, missing command, related flag, crashes)
- [ ] T014 [US2] Equivalence steps for E50 (S, P) and E04 (D, P) in tests/evidence/entries/equiv_entry.cmake: OK printed
  only on an ok comparator verdict, FAIL_REGULAR_EXPRESSION for a different verdict, one planted differing case must
  fail; registered method seeds handled per MG-942 R12
  Note (2026-12-07): E50 part done as research.r7_equiv_e50 (OK only when every check holds; FAIL: lines fail the test; planted differing case detected); E04 open.
- [ ] T015 [US2] Failure paths per entry (technical failure, not_estimable, not_run) old vs new, same records and unit
  class; a planted raising statistic gives "analysis_error: <type>"; E50 freeze sizing still not_sized (freeze --check)
  Note (2026-12-07): E50 failure paths done (validate/repair exclusions, missing-key exit 5, MG-909 exit 7, extra/reordered calls); planted raising statistic and E04 open.
- [ ] T016 [US2] Write docs/lab/engineering/rounds/round7/equivalence/e50.md and e04.md: inputs and classes, per-field
  verdicts (no S estimates), constants census, silent-default census with citations, failure-path records, code-identity
  fields (plan.json addition), path-map proposals, the E04 pre-run-row gap (research S8); unproven items as deviations
  Note (2026-12-07): e50.md written; e04.md open (parked).

## Phase 5: User Story 3 - Constants, pinned behaviours and refusals (P2)

- [ ] T017 [P] [US3] Describe and override tests: every constant with the old value; only the listed names overridable;
  registered-mode refusal; result-check rejection
  Note (2026-12-07): E50 part done (describe: every constant, MAX_CODES and RESAMPLES overridable, the four notes; registered refusal); E04 open.
- [X] T018 [P] [US3] E50 pinned tests: four arms A-D per item paired by item with `--provider mock --info
  code|locator|hint|fix`; repairer pin recorded; raw.json listed in raw_tables; support/contrary/null/too-few-codes
  Note (2026-12-07): covered by the P cases (four arms per item, mock provider argv, repairer pin, raw.json bytes, support/contrary/null/too-few).
- [ ] T019 [P] [US3] E04 pinned/T3 tests: refused planting excluded from the primary and named in the exclusions (the
  test also states the unported listing/sensitivity half); related pairs only in the sensitivity view; folds; limit p
  Note (2026-12-07): open (E04 parked).
- [ ] T020 [US3] Condition 9/10 and O10 tests: key-presence over the D9 captures; planted missing required keys (e.g.
  `result.errors_after`, `report.occurrences`) exit 5 naming key and file; optional keys keep old defaults
  (`reply_sha256`, `fixes`, `max_overlap`, `stage`); unlisted/other-run/missing/hash-mismatch/extra/reordered calls
  Note (2026-12-07): E50 part done (errors_after, outcome, severity, edits end exit 5; reply_sha256 and fixes optional; MG-909 refusals, extra, reordered); E04 open.
- [ ] T021 [US3] Register research.r7_equiv_e50 (TIMEOUT 1800) and research.r7_equiv_e04 (TIMEOUT 600) in
  tests/r6/experiments.cmake with OK only on ok outcomes and FAIL_REGULAR_EXPRESSION, each with a planted failing verdict
  Note (2026-12-07): research.r7_equiv_e50 registered (TIMEOUT 1800) in tests/evidence/entries/CMakeLists.txt beside the M5 oracle fixtures (as MG-942); 109 checks OK in 804 s; E04 open.

## Phase 6: Polish

- [X] T022 `freeze --check` OK; frozen text unchanged; home-path and secret scan of new files clean
  Note (2026-12-07): freeze --check: frozen: OK after the final merge; no registration file touched; home-path scan of changed files clean.
- [X] T023 Full Release ctest after the final `git merge main` (build token); record counts here
  Note (2026-12-07): targeted tests after the final main merge (ddf7f42a4; owner rule 2 replaces the full run): research.r7_ 10/10, research.r6_e32 2/2, r6_e39 3/3, r6_e50 and the raw-table users r6_e02/e10/e17/e29/e31/e43/e47/e50 10/10 (after the E39-oracle fix 8118a8a70), r6_e59 2/2, evidence. 19/19 (r7_endpoint_poller failed once under gate load, passed on rerun), core.r7_stats 13/13, core.r6_stats 1/1, governance. 288/288 (temp_cleanup and r6_test_honesty fixed in a2d4df0e2; r6_ledger_lint timeout and r6_spec_frozen_at_gate under gate load passed on rerun), docs. 48/48; after the last harness edit research.r7_equiv_e39/e32/e50 OK (52/99/109 checks).

## Dependencies

T001-T002, then T003-T004, then US1 (T005-T010); US2 and US3 after US1, in parallel; T022-T023 last. Parallel pairs:
T005/T006, T008/T009, T012/T013, T017/T018/T019.

## Implementation Strategy

MVP: E50 (fewer adaptive branches once the stages exist), then E04. Commit per task; one full ctest at the end.

## Phase 7: Convergence

- [ ] T024 Run E50's S class with the full code registry and RESAMPLES 200 on the three dev songs (old vs new through
  the runner, contrasts compared) and record the verdict in docs/lab/engineering/rounds/round7/equivalence/e50.md per
  plan: inputs S (partial)
- [ ] T025 Check in research.r7_equiv_e50's bounded dry run that the new run's manifest lists raw.json in raw_tables
  with its sha256, as the old run's does, per T018 / FR pinned raw table (partial)
