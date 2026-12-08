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

- [X] T001 Merge main; confirm M1's entry framework, MG-942's shared R1 (`--root`, `--stage`), R8 (analysis_error) and
  T005 (raw-table writer) are on the branch, and MG-913 (`studio corpus census|read`), G7a/G7b, G1, G6, G4 on main;
  record the oracle revision in specs/943-mg-943-migrate-e50-e04-to-cli/quickstart.md
  Note (2026-12-07): the branch starts at main 19d282eb1 (main had not moved at the start); MG-913 was not on main then, so E04 was parked; MG-913 reached main later at c4cffbeea (G6 merge), after E50 was done: E04 is unblocked for a follow-up (reversible lead decision: the group hands E04, E56 and E58 back rather than overrun the slot). Oracle revision 19d282eb1 recorded in quickstart.md.
  Note (2026-12-07, resumed in slot-1): main merged after MG-913 (c4cffbeea), C36, M2, M4 and OA; E04's oracle is main 99dda71f1 (after C36), recorded in e04.md and tests/evidence/entries/CMakeLists.txt.
- [X] T002 Fill the "cited at implementation" emitter lines of research.md S7 (diagnostics list, validate diagnostics,
  fixes edits, studio help, lab detect report) in specs/943-mg-943-migrate-e50-e04-to-cli/research.md and both contracts
  Note (2026-12-07, resumed in slot-1): S7 citations filled in research.md; contracts/entry-e04.md updated to the implemented stages (catalog, plan) and the studio `corpus read` call.

## Phase 2: Foundational

- [X] T003 Add the `inputs_read` envelope list (studio-written files read from inside the run folder, with sha256;
  outside the run folder refused exit 7 `entry.refused.outside_run`) to tools/evidence/entries/entry.h/entry.cpp and
  list it in the runner manifest in scripts/experiments/run_experiment.py, unless M1 already provides it
  Note (2026-12-07, resumed in slot-1): not added (reversible lead decision, e04.md): E04 reads labels.json only from the run folder's cases/<id>/ path that the analysis builds itself, and E56/E58 need none; open.
  Note (2026-12-08, slot-1): done: EntryOutput::inputsRead and readRunInput() in tools/evidence/entries/entry.h/.cpp (lexically normalised path inside the run folder, listed with its sha256; absolute, root-named, empty, '.' or escaping paths refused exit 7 entry.refused.outside_run; an absent file is not listed); `entry analyze` returns `inputs_read`; e04.cpp reads labels.json through it; scripts/experiments/run_experiment.py lists inputs_read in the manifest when non-empty. research.r7_equiv_e04 checks the listed paths and hashes equal the run's cases/*/labels.json. The C++ runner (mg_evidence run) does not list it yet (follow-up, amendments/001.md).
- [X] T004 Unit tests for T003 in tests/evidence/entries/test_entries.cpp (inside path accepted and listed, outside path
  refused)
  Note (2026-12-07, resumed in slot-1): open with T003.
  Note (2026-12-08, slot-1): done: tests/evidence/entries/test_entries.cpp (evidence.r7_entries_unit): inside path read and listed with sha256, normalised form listed, absent file nullopt and unlisted, '../', escaping, empty, '.' and absolute paths refused exit 7 and never listed.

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
- [X] T006 [P] [US1] Write tools/evidence/entries/e04.cpp: constants (contracts/entry-e04.md; BRIEFS, USE_TRANSFORMS,
  LEVELS, RESAMPLES overridable; RAW_TABLE_NOT_REPRESENTABLE verbatim), `plan` stage (S4: seeds fixture, sorted genres,
  recorded corpus census/read, negative arithmetic, plan.json), full analysis: exclusions per the old call() rule,
  "no planted occurrence" and adapter-pairing exclusions, positive_result, negative flags and scores, screen flag
  (outcome "hit") and score (max_overlap or 0.0), cases.json, recall rows, recall by transform, false positives per
  source (primary and sensitivity views; source c not_estimable with the MG-286 reason), AUC rows (indexed cluster
  bootstrap, oracle mid-rank AUC), Youden calibration, primary (limit p), MDE, outcome, reason and notes; refused
  plantings excluded from the primary; related_by_construction never unrelated negatives
  Note (2026-12-07, resumed in slot-1): tools/evidence/entries/e04.cpp (catalog and plan stages, full replay, C36 listing and sensitivity ported).
- [X] T007 [US1] Register both entries in tools/evidence/entries/entry.h/entry.cpp and tools/evidence/CMakeLists.txt
  Note (2026-12-07): E50 registered (entry.cpp allEntries, tools/evidence/CMakeLists.txt); E04 open (parked).
  Note (2026-12-07, resumed in slot-1): E04 registered (entry.h, entry.cpp allEntries, tools/evidence/CMakeLists.txt).
- [X] T008 [P] [US1] Rewrite scripts/experiments/e50/analysis.py as a step list (`EVIDENCE_ENTRY = "E50"`), 50-120 lines
  Note (2026-12-07): 87 lines.
- [X] T009 [P] [US1] Rewrite scripts/experiments/e04/analysis.py as a step list (`EVIDENCE_ENTRY = "E04"`): catalog,
  declared corpus calls, plan stage, case loop with the one occurrence check, screen reference preparation (same bytes),
  negatives, one full analysis; 50-120 lines
  Note (2026-12-07, resumed in slot-1): 90 lines; keeps `import corpus` only for missing_local_sources (decision in e04.md and the contract).
- [X] T010 [US1] Source-scan test (shared M1 scan or tests/evidence/entries/test_entries.cpp): line counts, no
  `import stats`/`corpus`, no regex, hashing, selection or statistics in either script
  Note (2026-12-07): E50 part done inside research.r7_equiv_e50 (source_problems: 50-120 lines, no stats/hashlib/re/selection functions, planted function caught); E04 open.
  Note (2026-12-07, resumed in slot-1): E04 part done in research.r7_equiv_e04 (source_problems: 50-120 lines, no stats, random, hashlib, re or selection code; planted function caught).

## Phase 4: User Story 2 - Equivalence proof (P1)

- [X] T011 [US2] Point tests/r6/e50/test_e50.py and tests/r6/e04/test_e04.py at the `--old-rev` export (load path only;
  keep tests/r6/e32/test_e32.py's E04 load path on the same export); run research.r6_e50, research.r6_e04, research.r6_e32
  Note (2026-12-07): E50 part done (research.r6_e50 on the oracle export); E04 open.
  Note (2026-12-07, resumed in slot-1): test_e04.py loads the E04 oracle; test_e32.py reads its E04 path lazily from MG_R7_ORACLE_E04 (same export); research.r6_e04, research.r6_e32 and research.r7_equiv_e32 pass.
- [X] T012 [P] [US2] E50 inputs under tests/evidence/entries/e50/: S = three dev songs as the SONGS folder of a planted
  root with the full code registry and RESAMPLES 200 (contrasts compared), plus a MAX_CODES 3 run (too-few-codes path);
  P = recordings of the old test's simulated outcomes; sha256 manifest
  Note (2026-12-07): E50 replaced by the harness (decision in quickstart.md): P = the old simulator on a dev-song planted root recorded per run as MG-909 files; S = bounded real-binary dry run (MAX_CODES 3) on three dev songs; no checked-in input folder. The full-registry S run is listed as not yet proven in e50.md.
  Note (2026-12-07, resumed in slot-1): the harness replaces the input folder (decision in quickstart.md); closed with E50's not-yet-proven S run kept as T024.
- [X] T013 [P] [US2] E04 inputs under tests/evidence/entries/e04/: D = real recordings on dev songs on a planted root
  (BRIEFS 2, USE_TRANSFORMS 2, LEVELS [1, 2]; D9 captures with manifest); P = recordings of the old test's simulated
  cases (all found, missed type, missing command, related flag, crashes)
  Note (2026-12-07, resumed in slot-1): P built per run by research.r7_equiv_e04 from the old simulator on a planted dev-song root; D is the bounded live run (2 songs x 2 transforms x 2 levels) of old and new through the runner; no committed D9 captures (key presence checked live). The full-size D run (672 cases) is listed as not yet proven in e04.md.
- [X] T014 [US2] Equivalence steps for E50 (S, P) and E04 (D, P) in tests/evidence/entries/equiv_entry.cmake: OK printed
  only on an ok comparator verdict, FAIL_REGULAR_EXPRESSION for a different verdict, one planted differing case must
  fail; registered method seeds handled per MG-942 R12
  Note (2026-12-07): E50 part done as research.r7_equiv_e50 (OK only when every check holds; FAIL: lines fail the test; planted differing case detected); E04 open.
  Note (2026-12-07, resumed in slot-1): E04 part done as research.r7_equiv_e04 (OK only when every check holds; planted differing case detected).
- [X] T015 [US2] Failure paths per entry (technical failure, not_estimable, not_run) old vs new, same records and unit
  class; a planted raising statistic gives "analysis_error: <type>"; E50 freeze sizing still not_sized (freeze --check)
  Note (2026-12-07): E50 failure paths done (validate/repair exclusions, missing-key exit 5, MG-909 exit 7, extra/reordered calls); planted raising statistic and E04 open.
  Note (2026-12-07, resumed in slot-1): E04 failure paths compared (plant timeout/crash, refused plantings, no occurrence, broken detect pairing, missing command, single song); a raising statistic is unreachable on these inputs (e04.md); the runner end of R8 is checked in research.r7_equiv_e32. Open only for a planted raising case.
  Note (2026-12-08, slot-1): done: the R8 test-mode throw hook (`__raise` test override, entry.cpp; refused in registered mode like every override) gives exit 1 entry.analysis_error "<type>: planted raise"; raising_case in tests/r6/e50/test_e50_entry.py (stats.cluster_mean_t raises on the old side) and tests/r6/e04/test_e04_entry.py (old.stats.cluster_mean_t) compare the old raise with the hook through the real runner Context: same exception type, same not_run "analysis_error: <type>" record. Freeze sizing unchanged (freeze --check).
- [X] T016 [US2] Write docs/lab/engineering/rounds/round7/equivalence/e50.md and e04.md: inputs and classes, per-field
  verdicts (no S estimates), constants census, silent-default census with citations, failure-path records, code-identity
  fields (plan.json addition), path-map proposals, the E04 pre-run-row gap (research S8); unproven items as deviations
  Note (2026-12-07): e50.md written; e04.md open (parked).
  Note (2026-12-07, resumed in slot-1): e04.md written.

## Phase 5: User Story 3 - Constants, pinned behaviours and refusals (P2)

- [X] T017 [P] [US3] Describe and override tests: every constant with the old value; only the listed names overridable;
  registered-mode refusal; result-check rejection
  Note (2026-12-07): E50 part done (describe: every constant, MAX_CODES and RESAMPLES overridable, the four notes; registered refusal); E04 open.
  Note (2026-12-07, resumed in slot-1): E04 part done (describe: every old constant, BRIEFS, USE_TRANSFORMS, LEVELS and RESAMPLES overridable; overrides in registered mode exit 7 entry.refused.overrides_registered). Result-check rejection relies on the M1 check-result tests.
- [X] T018 [P] [US3] E50 pinned tests: four arms A-D per item paired by item with `--provider mock --info
  code|locator|hint|fix`; repairer pin recorded; raw.json listed in raw_tables; support/contrary/null/too-few-codes
  Note (2026-12-07): covered by the P cases (four arms per item, mock provider argv, repairer pin, raw.json bytes, support/contrary/null/too-few).
- [X] T019 [P] [US3] E04 pinned/T3 tests: refused planting excluded from the primary and named in the exclusions (the
  test also states the unported listing/sensitivity half); related pairs only in the sensitivity view; folds; limit p
  Note (2026-12-07): open (E04 parked).
  Note (2026-12-07, resumed in slot-1): done in research.r7_equiv_e04: refused plantings listed and counted as misses in the sensitivity (C36 ported, so the unported half no longer applies), related pairs only in the sensitivity view, folds equal the old split, limit p.
- [X] T020 [US3] Condition 9/10 and O10 tests: key-presence over the D9 captures; planted missing required keys (e.g.
  `result.errors_after`, `report.occurrences`) exit 5 naming key and file; optional keys keep old defaults
  (`reply_sha256`, `fixes`, `max_overlap`, `stage`); unlisted/other-run/missing/hash-mismatch/extra/reordered calls
  Note (2026-12-07): E50 part done (errors_after, outcome, severity, edits end exit 5; reply_sha256 and fixes optional; MG-909 refusals, extra, reordered); E04 open.
  Note (2026-12-07, resumed in slot-1): E04 part done: planted missing result.matches, report.occurrences, outcome and labels occurrences[].track exit 5 naming key and file; omitted max_overlap and match score keep 0.0; MG-909 refusals, extra and reordered calls.
- [X] T021 [US3] Register research.r7_equiv_e50 (TIMEOUT 1800) and research.r7_equiv_e04 (TIMEOUT 600) in
  tests/r6/experiments.cmake with OK only on ok outcomes and FAIL_REGULAR_EXPRESSION, each with a planted failing verdict
  Note (2026-12-07): research.r7_equiv_e50 registered (TIMEOUT 1800) in tests/evidence/entries/CMakeLists.txt beside the M5 oracle fixtures (as MG-942); 109 checks OK in 804 s; E04 open.
  Note (2026-12-07, resumed in slot-1): research.r7_equiv_e04 registered (TIMEOUT 1800, longer than planned: 11 P cases plus the bounded D run) in tests/evidence/entries/CMakeLists.txt beside the M5 fixtures.

## Phase 6: Polish

- [X] T022 `freeze --check` OK; frozen text unchanged; home-path and secret scan of new files clean
  Note (2026-12-07): freeze --check: frozen: OK after the final merge; no registration file touched; home-path scan of changed files clean.
- [X] T023 Full Release ctest after the final `git merge main` (build token); record counts here
  Note (2026-12-07): targeted tests after the final main merge (ddf7f42a4; owner rule 2 replaces the full run): research.r7_ 10/10, research.r6_e32 2/2, r6_e39 3/3, r6_e50 and the raw-table users r6_e02/e10/e17/e29/e31/e43/e47/e50 10/10 (after the E39-oracle fix 8118a8a70), r6_e59 2/2, evidence. 19/19 (r7_endpoint_poller failed once under gate load, passed on rerun), core.r7_stats 13/13, core.r6_stats 1/1, governance. 288/288 (temp_cleanup and r6_test_honesty fixed in a2d4df0e2; r6_ledger_lint timeout and r6_spec_frozen_at_gate under gate load passed on rerun), docs. 48/48; after the last harness edit research.r7_equiv_e39/e32/e50 OK (52/99/109 checks).
  Note (2026-12-07, resumed in slot-1): targeted tests after the last merge of main (owner rule 2): (a) the M5 feature tests (research.r6_e39/e32/e50/e04/e56/e58, the raw-table users r6_e02/e10/e17/e29/e31/e43/e47, every research.r7_ and evidence. test) 75/75 (evidence.r7_endpoint_poller failed once under load, passed alone); (b) governance|docs 335/335 after governance.r7_corpus_single_reader was fixed (the three new harnesses named the source list literally; now corpus.SOURCES_FILE, no allow-list change), research.r7_equiv_e04/e56/e58 re-run OK; (c) the touched areas are the same tests/r6 and tests/evidence suites.

## Dependencies

T001-T002, then T003-T004, then US1 (T005-T010); US2 and US3 after US1, in parallel; T022-T023 last. Parallel pairs:
T005/T006, T008/T009, T012/T013, T017/T018/T019.

## Implementation Strategy

MVP: E50 (fewer adaptive branches once the stages exist), then E04. Commit per task; one full ctest at the end.

## Phase 7: Convergence

- [X] T024 Run E50's S class with the full code registry and RESAMPLES 200 on the three dev songs (old vs new through
  the runner, contrasts compared) and record the verdict in docs/lab/engineering/rounds/round7/equivalence/e50.md per
  plan: inputs S (partial)
  Note (2026-12-08, slot-1): done: `test_e50_entry.py --full-s` (manual, never in ctest) runs S with the full code registry and RESAMPLES 200 on the three dev songs, old vs new through the runner; verdict recorded in docs/lab/engineering/rounds/round7/equivalence/e50.md.
- [X] T025 Check in research.r7_equiv_e50's bounded dry run that the new run's manifest lists raw.json in raw_tables
  with its sha256, as the old run's does, per T018 / FR pinned raw table (partial)
  Note (2026-12-08, slot-1): done: bounded_dry_runs in tests/r6/e50/test_e50_entry.py checks old and new manifests' raw_tables are equal and name raw.json with its sha256 when the run writes it.
