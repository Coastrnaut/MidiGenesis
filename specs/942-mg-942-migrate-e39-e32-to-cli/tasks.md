---

description: "Task list for MG-942 (E39 and E32 migration to the CLI with their equivalence proofs)"

---

# Tasks: Migrate E39 specification curve and E32 near-duplicate calibration to the CLI with their equivalence proofs

**Input**: Design documents from `specs/942-mg-942-migrate-e39-e32-to-cli/`
**Prerequisites**: plan.md, spec.md, research.md (R1-R11), data-model.md, contracts/entry-e39.md, contracts/entry-e32.md

**Tests**: required by the spec (FR-017, FR-019, SC-005, SC-006): pinned, T3, refusal, failing-verdict, key-presence
and equivalence tests.

Rules for every task: builds and ctest only through the build token at below-normal priority (`-j 8`); never
`--bin-root`, never registered entries on registered inputs, never out/r6-holdout or its backup (prune
out/r6-holdout before any find/grep under out/ or the repository root); no provider or paid call; no attribution lines
or home paths in committed files; commit after each task.

## Phase 1: Setup

- [X] T001 Merge main; confirm M1's entry framework (tools/evidence/entries/entry.h, recorded.h, pyjson.h, the runner's
  `EVIDENCE_ENTRY` hook and `ctx.evidence`), G7a/G7b stats (MG-899..905, `mg::xstats::specificationCurve`,
  `validateMultiverse`, `curveSvg`), G1 (MG-906..909), G6 and G4 are on main; record the oracle revision (merge-base
  before the script rewrites; at or after the C29 merge when C29 is on main, else a divergence note) in
  specs/942-mg-942-migrate-e39-e32-to-cli/quickstart.md
- [X] T002 Re-verify the emitter citations of contracts/entry-e32.md (src/cli/studio_album_duplicates.cpp,
  src/analysis/album_duplicates.cpp, src/analysis/similarity_representations.cpp, the studio help envelope) on the
  merged revision and update the line numbers in specs/942-mg-942-migrate-e39-e32-to-cli/contracts/entry-e32.md

## Phase 2: Foundational (shared with MG-943/944)

- [X] T003 Add R1 to the shared command in tools/evidence/entries/entry.h and entry.cpp: optional `--root DIR`
  (EntryInput.root; exit 2 `entry.usage.root_required` for entries that need it) and `--stage NAME` (default `full`,
  unknown stage exit 2), unless M1 already provides an equivalent; pass `--root ctx.root` from `ctx.evidence` in
  scripts/experiments/run_experiment.py
- [X] T004 Add an exception guard in tools/evidence/entries/entry.cpp: an exception escaping an analysis exits with
  `entry.analysis_error` carrying the Python type name (std::overflow_error -> OverflowError), and the runner records
  not_run "analysis_error: <type>" with the old deviation line shape (R8, condition 5)
- [X] T005 Port stats.py `raw_row`/`write_raw_table` once (entry.cpp or mg_core) if neither M1 nor MG-904 has, for reuse
  by MG-943 (E50) (moved to MG-943 T005 with E50, its only user in this group; see quickstart.md)
- [X] T006 Unit tests for T003-T004 in tests/evidence/entries/test_entries.cpp: missing `--root`, unknown stage, a planted
  throwing analysis gives the analysis_error record (asserted in tests/r6/e39/test_e39_entry.py and tests/r6/e32/test_e32_entry.py, following main's E59 harness pattern; quickstart.md divergence note)

## Phase 3: User Story 1 - E39 and E32 as short step lists (P1)

**Goal**: both scripts 50-120 lines, no statistics. **Independent test**: line count and source scan; dev dry run on a
planted root produces the old run files.

- [X] T007 [P] [US1] Write tools/evidence/entries/e39.cpp: constants table (contracts/entry-e39.md; RESAMPLES 1999 the only
  overridable), primaries from the registry (`C\d\d-R\d+`, family then member order, first occurrence), source() with
  the old reason order and texts, declaration() with skipped dimensions, analyse() via `validateMultiverse`,
  zero_differences counted before the sign-zero branch (abs(frozen) <= 1e-12), `specificationCurve(decl, rows, frozen,
  "result.json")`, curves/<name>.json (indent 1, sorted, allow_nan false, LF) and .svg, summarise(), controls first with
  the `sha256(json.dumps(raw, sort_keys=True))` hash, frozen-beside.json, not_covered with m2 "mixed", outcome rules
  (void control, no labelled primary, support with the median share); file keys read with old defaults (R2)
- [X] T008 [P] [US1] Write tools/evidence/entries/e32.cpp: constants table (contracts/entry-e32.md; RESAMPLES the only
  overridable), route stage (catalog commands, `lab plant --transform` enum, `album create --file`, `album add-track
  --song`, `album duplicates`, `auto album --guard`, the pair fixture and `*.json` briefs under `--root`; same item texts
  and order), the call() exclusion rule per recorded call (R6), pair rebuilding from steps.json units (R5) and the guard
  reports via need() for required keys and old defaults for optional ones (R7), `grade` exactly: folds
  (PyRandom(20261203).shuffle, first 12 = A), calibrate (candidates sorted distinct scores + inf, share <= 0.05),
  cross-fit flags, per-song recall, related_by_construction and out-of-24 pairs never negatives, Wilson rates,
  detector McNemar (fingerprint not_estimable when absent), RT-C18-1 AUC (NaN -> upheld null), part-2 summary
  (Wilcoxon two-sided, Hodges-Lehmann with RESAMPLES), primary_p (limit p when all equal, sign-test fallback),
  200-step t_interval over `xstats::tSf`, MDE 0.52 x SD, outcome, reason and notes texts
- [X] T009 [US1] Register both entries in tools/evidence/entries/entry.h/entry.cpp allEntries() and
  tools/evidence/CMakeLists.txt
- [X] T010 [P] [US1] Rewrite scripts/experiments/e39/analysis.py as a step list (`EVIDENCE_ENTRY = "E39"`, one
  `ctx.evidence(["entry", "analyze", ...])` call), 50-120 lines
- [X] T011 [P] [US1] Rewrite scripts/experiments/e32/analysis.py as a step list (`EVIDENCE_ENTRY = "E32"`): record the
  catalog, call the route stage and stop on not_run, then the plant/album/pair/auto-album loops with the old argv and
  order, steps.json units (R5), one full analysis call; 50-120 lines
- [X] T012 [US1] Source-scan test in tests/evidence/entries/test_entries.cpp (or the shared step-list scan of M1): both
  scripts 50-120 lines, no `import stats`, no statistics, threshold, curve or hashing code

## Phase 4: User Story 2 - Equivalence proof (P1)

**Goal**: identical or within-tolerance fields on allowed inputs. **Independent test**: `mg_evidence equiv run` per entry.

- [X] T013 [US2] Point tests/r6/e39/test_e39.py and tests/r6/e32/test_e32.py at the `mg_evidence equiv export --old-rev`
  folder (diff changes only the `ANALYSIS =` path; E32's E04 load path unchanged); run research.r6_e39 and research.r6_e32
- [X] T014 [P] [US2] Build E39 S inputs under tests/evidence/entries/e39/: the old test's planted root (planted registry
  members, source folders including no-raw-table, hash-differs, not-representable and sign-zero cases, the two controls,
  planted family table) plus generated planted tables from non-registered seeds, with a sha256 manifest (generated deterministically inside tests/r6/e39/test_e39_entry.py from the old test's planted_root, so no committed fixture files or manifest; reversible lead decision)
- [X] T015 [P] [US2] Build E32 inputs under tests/evidence/entries/e32/: D = real studio recordings on dev songs
  (tests/fixtures/mgl/genres) placed as main-NN on a planted root with a planted pair fixture and briefs (D9 captures,
  sha256 manifest); P = recordings of the old test's simulated cases (planted scores, refused plantings, missing
  fixture, fold without reuse negatives) under one test run id
  Note (2026-12-07): P done inside research.r7_equiv_e32 (the old simulated cases recorded as MG-909 files per run, no checked-in folder); D not built (see T027): open with this deviation note.
  Note (2026-12-08, slot-1): D built: d_root_files() in tests/r6/e32/test_e32_entry.py plants the development songs tests/fixtures/mgl/genres as main-01..24, two reuse copies, a two-pair fixture (one reuse, one unrelated pair) and the development album brief clean-4; `--capture` (never ctest) records the real studio replies under tests/evidence/entries/e32/ with a sha256 manifest. Finding: this build's real catalog lacks the routes E32 needs (lab plant has no transform enum, album add-track takes --mgl not --song, auto album has no --guard), so the real D run ends not_run route_missing; d_route() runs old and new on that root in research.r7_equiv_e32 and checks identical results and calls, and an ABSENT check keeps the capture showing the missing routes. The guard reply keys come from direct real `album create/add-track/duplicates` calls on development songs (flagged and clear albums), checked by CAP.check with a planted missing key (reversible lead decision, amendments/001.md).
- [X] T016 [US2] Equivalence step in tests/evidence/entries/equiv_entry.cmake for E39 (S) and E32 (D, P): old export vs
  new via `mg_evidence equiv run --dev-bin`, per-field verdicts; the step prints its OK line only when the comparator
  verdict is ok, and FAIL_REGULAR_EXPRESSION catches a different verdict; one planted differing case must fail
  (E39's sample seed 20261203 and E32's FOLD_SEED/PLANT_SEEDS/ALBUM_SEEDS are registered method constants, not input
  seeds: if the comparator's registered_seed refusal fires, handle it as M1's H7 does, overriding only input seeds and
  listing the case in the report, never changing a method constant) (done in the Python harnesses as main's E59 does: field-by-field and byte-for-byte comparison against the in-process oracle, planted differing case detected; no equiv_entry.cmake)
- [X] T017 [US2] Failure paths per entry (one technical failure, one not_estimable, one not_run) old vs new with the same
  records and unit class; E32 planted McNemar overflow (or test-mode throw hook) gives "analysis_error: OverflowError"
  Note (2026-12-07): technical failure, not_estimable and not_run paths are covered by the P cases (refused plantings and crashes excluded with identical records, missing fixture and fold without reuse negatives not_estimable, registered-mode refusal); no E32 input reaches a raising statistic (two songs minimum for t_interval; the exact McNemar uses big integers in both the oracle and the PyInt port, so it never overflows), so the raising path is checked at the runner: research.r7_equiv_e32 raising_cases (an entry analyze exit 1 entry.analysis_error "OverflowError: ..." raises OverflowError in the runner context; ForwardingContext fixed to do the same, 0e9432d74). Reversible lead decision: no test-mode throw hook in e32.cpp.
- [X] T018 [US2] Write docs/lab/engineering/rounds/round7/equivalence/e39.md and e32.md: inputs and classes, per-field
  verdicts (no S-input estimate written), constants census, old-silent-default census (required or optional with
  citation), failure-path records, code-identity fields, path-map row proposals (old function -> new command, commit,
  test names); any unproven item reported as a deviation

## Phase 5: User Story 3 - Constants, pinned behaviours and refusals (P2)

**Goal**: B1, pinned and T3 tests, condition 9/10. **Independent test**: `ctest -R "^research\.r7_equiv_e(39|32)$"`.

- [X] T019 [P] [US3] Describe tests: every constant of both entries with the old value; only RESAMPLES overridable;
  `--test-overrides` writes `overrides` into result.json and manifest; registered mode refuses (exit 7
  entry.refused.overrides_registered); `entry check-result` rejects a registered result with overrides
- [X] T020 [P] [US3] E39 pinned and T3 tests: raw.json with sha in raw_tables labelled; no raw table -> not_run "no raw
  table"; hash differs -> not_run; not representable -> not_covered mixed; result.json byte-identical with and without
  the table apart from the affected entries and raw_tables; 216 specifications unsampled and the 512 sample rule; 8-of-17
  coverage on the planted C13 mapping; robust/fragile controls and the void case; zero_differences exact count on a
  planted table including the sign-zero case (C29); frozen estimate reproduced (baseline identity); no p in result.json
- [X] T021 [P] [US3] E32 pinned tests: threshold frozen on one fold and tested on the other; folds equal the E04 folds;
  related_by_construction pairs never negatives; limit p and sign-test fallback notes; route_missing text and order
- [X] T022 [US3] Condition 9/10 tests: key-presence test over the D9 captures for every key e32.cpp reads; planted
  missing required key (e.g. `report.pairs`, `pair.span_max`) exits 5 naming key and file; optional keys
  (`resemblance`, `fingerprint`, `error.code`) keep old defaults; O10 refusals (unlisted, other run, missing, hash
  mismatch, extra or reordered call) give MG-909 records; E39 call log is empty
- [X] T023 [US3] Register research.r7_equiv_e39 (TIMEOUT 1800) and research.r7_equiv_e32 (TIMEOUT 600) in
  tests/r6/experiments.cmake with PASS_REGULAR_EXPRESSION on an OK line printed only on ok outcomes and
  FAIL_REGULAR_EXPRESSION for a failing verdict; include the planted failing-verdict case in each
  Note (2026-12-07, resumed in slot-1): targeted tests after the last merge of main (owner rule 2): (a) the M5 feature tests (research.r6_e39/e32/e50/e04/e56/e58, the raw-table users r6_e02/e10/e17/e29/e31/e43/e47, every research.r7_ and evidence. test) 75/75 (evidence.r7_endpoint_poller failed once under load, passed alone); (b) governance|docs 335/335 after governance.r7_corpus_single_reader was fixed (the three new harnesses named the source list literally; now corpus.SOURCES_FILE, no allow-list change), research.r7_equiv_e04/e56/e58 re-run OK; (c) the touched areas are the same tests/r6 and tests/evidence suites.

## Phase 6: Polish

- [X] T024 `freeze --check` OK; confirm byte-unchanged entry text, claim-table rules, registry, decision-rules.md and
  pre-run rows; secret/home-path scan of new files clean
  Note (2026-12-07): freeze --check: frozen: OK after the final merge; no registration file touched; home-path scan of changed files clean.
- [X] T025 Full Release ctest after the final `git merge main` (through the build token); record counts in this file
  Note (2026-12-07): targeted tests after the final main merge (ddf7f42a4; owner rule 2 replaces the full run): research.r7_ 10/10, research.r6_e32 2/2, r6_e39 3/3, r6_e50 and the raw-table users r6_e02/e10/e17/e29/e31/e43/e47/e50 10/10 (after the E39-oracle fix 8118a8a70), r6_e59 2/2, evidence. 19/19 (r7_endpoint_poller failed once under gate load, passed on rerun), core.r7_stats 13/13, core.r6_stats 1/1, governance. 288/288 (temp_cleanup and r6_test_honesty fixed in a2d4df0e2; r6_ledger_lint timeout and r6_spec_frozen_at_gate under gate load passed on rerun), docs. 48/48; after the last harness edit research.r7_equiv_e39/e32/e50 OK (52/99/109 checks).

## Dependencies

- T001-T002 first; T003-T006 (shared) block T007-T011. US1 (T007-T012) blocks US2 and US3. T013-T018 and T019-T023 may
  run in parallel after US1. T024-T025 last.
- Parallel: T007/T008, T010/T011, T014/T015, T019/T020/T021 touch disjoint files.

## Implementation Strategy

MVP: E39 (T007, T010, T020) since it has no studio calls; then E32. Commit per task; one full ctest at the end.

## Phase 7: Convergence

- [X] T026 Add a planted E32 raising case to tests/r6/e32/test_e32_entry.py (a recorded input that drives the McNemar
  overflow, or a test-mode throw hook in tools/evidence/entries/e32.cpp) and check the runner records not_run
  "analysis_error: OverflowError" as the old analysis does per FR-012 (partial)
  Note (2026-12-07): done as raising_cases in tests/r6/e32/test_e32_entry.py (runner-side mapping; the planted recorded input cannot drive a raise because no E32 statistic raises, see T017).
- [X] T027 Record and compare the E32 D class (real studio recordings on dev songs placed as main-NN on a planted root
  with a planted pair fixture and briefs) old vs new, or keep it listed as not yet proven in
  docs/lab/engineering/rounds/round7/equivalence/e32.md with the follow-up named per US2 / plan: inputs D, P (partial)
  Note (2026-12-07): kept listed as not yet proven in docs/lab/engineering/rounds/round7/equivalence/e32.md with the follow-up named (a D run on a planted 24-song root with dev songs once the pair and brief fixtures exist); reversible lead decision: a real-studio run over 24 planted songs exceeds the slot budget.
