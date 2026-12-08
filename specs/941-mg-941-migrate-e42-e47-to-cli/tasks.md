# Tasks: Migrate E42 and E47 to the CLI with equivalence proofs (MG-941)

**Input**: Design documents from `specs/941-mg-941-migrate-e42-e47-to-cli/`
**Prerequisites**: plan.md, spec.md, research.md (X1-X6), data-model.md, contracts/entries-e42-e47.md; MG-940 research
W1-W9
**Gate before Phase 2**: MG-907, MG-909 and M1's shared entry files on main and merged (MG-940 T001).
**Tests**: required by the spec (FR-010, FR-011, FR-013..FR-016, FR-018). Shares tests/evidence/entries/m4/ with
MG-940.
**Rules for every task**: dev, synthetic and planted inputs only (E42 registered briefs as class I parse records only);
never a registered statistic or registered mode; never read out/r6-holdout or its backup (prune out/r6-holdout before
any find/grep under out/ or the repository root); only the mock provider, labelled mock, never a model result; mg_core
stays Qt-free; no attribution lines or home paths in committed files; builds and ctest only through the build token at
below-normal priority with `-j 8` and `--timeout 900`.

## Phase 1: Setup

- [X] T001 Reuse MG-940 T001-T003 (M1 wait and main merge, oracle sha and `mg_evidence equiv export`, m4 test folder); write the oracle sha into docs/lab/engineering/rounds/round7/equivalence/e42.md and e47.md
- [X] T002 Check whether the C13 raw-table writer (`raw_row`, `write_raw_table`) is on main in C++ (search src/analysis/experiment_stats* and tools/evidence/entries for rawRow); if not, port it into tools/evidence/entries/entry.cpp beside the M1 helpers with a byte-identity test against stats.py output (shared design D4 note)
  - Note (implement): taken verbatim from M1 (rawRow/writeRawTable in entry.cpp); byte identity proven by raw.json in research.r7_equiv_e47.

## Phase 2: Foundational

- [X] T003 Add e42.cpp and e47.cpp to tools/evidence/CMakeLists.txt and one registration line each in tools/evidence/entries/entry.cpp; declare each entry's expected call plan (the old calls only, FR-006); reuse MG-940 T004's registered-result rejection of `overrides`
- [X] T004 Confirm each src file:line of contracts/entries-e42-e47.md at the merge-base (studio_song.cpp genre and provider writers, studio_critique_counterfactual.cpp pair and arm writers) and fill the arm-key citations; wording note only if a line moved
  - Note (implement): genre writer cited (studio_song.cpp:526); counterfactual arm keys kept at the contract citation (studio_critique_counterfactual.cpp:82).
- [X] T005 Capture real studio outputs on D inputs for condition 9 with a sha256 manifest in tests/evidence/entries/m4/fixtures/captures/: `song create --until generate --plan-out` on a development brief (and with an announced genre fallback), the mock-provider plan, `critique counterfactual` on a development song (scored and unscored pairs, every arm)
  - Note (implement): not done as committed captures: live real outputs are read by the E47 D-class dry run and by research.r6_e42's bounded run on the oracle. Open.
  Note (2026-12-08, slot-1): done: tests/evidence/entries/m4/fixtures/captures/{e42,e47}/ hold real replies on development inputs (offline, mock provider only): song create --until generate --plan-out on a development prose brief and on a synthetic brief-targets sidecar whose genre hint names no profile (fallback_announced true), consent record, budget set and the mock-provider song create, critique counterfactual from the bounded E47 D run (scored and unscored pairs, every arm); manifest.json pins the sha256. E42 replies carry revision ids and temp names, so a recapture differs: the committed files are a snapshot.
- [X] T006 Implement or reuse a Python-compatible `round(x, 6)` for doubles in tools/evidence/entries/pyjson.cpp (research X3) with tests on half-way binary values
  - Note (implement): pyRound from tools/evidence/entries/pyjson (M1) reused; proven by byte-identical agreement.json intervals.

## Phase 3: User Story 1 - E42 (P1)

**Independent test**: `research.r7_equiv_e42`.

- [X] T007 [US1] Implement E42 constants and `describe` (THRESHOLD, RESAMPLES, BRIEFS, SEED, SONG, SET_DIR, EXPLICIT, FIELDS, DEVIATIONS verbatim; overridable RESAMPLES) in tools/evidence/entries/e42.cpp
- [X] T008 [US1] Implement E42 analysis: set check (LF-normalised sha256 per manifest file, missing briefs), probe status and defaults, plan fields per listed plan via mg_core `planFields` with the genre used, announced fields from `fallback_announced`, `compare` per pair, pair rows (status, parse_failure side, agree), clusters per brief in BRIEFS order, rates through `clusterBootstrapCi(mean, RESAMPLES, 20261203)` rounded to 6 places, fields, classes, silent defaults among stated fields, parse failures, mock summary, pairs.json, agreement.json, outcome and reason texts (weakest class by stable sort), in tools/evidence/entries/e42.cpp
- [X] T009a [US1] Implement `entry step --entry E42 --step pair-fields --run DIR` (pair rows with fields and statuses only, no rate, no result.json) in tools/evidence/entries/e42.cpp
- [X] T009 [US1] Rewrite scripts/experiments/e42/analysis.py as a step list: brief file writes, probe, original and paraphrase `song create` calls in the old order, mock setup and reply/mock calls with the mock script files, steps.json with plan paths and sha256, `entry analyze --entry E42`; 50-120 lines
- [X] T010 [US1] Point tests/r6/e42/test_e42.py at the exported oracle (load path only)
- [X] T011 [P] [US1] Tests in tests/evidence/entries/m4/test_m4_entries.cpp: describe census; agreement unit = brief (pinned: clusters are briefs, pairs counted per brief); planted tempo-defect and dropped-section replies give the old per-field rates; refusals (5 recorded-input reasons, unlisted plan file); call-log extra and reordered call; overrides (2 planted); missing required key (`genre.used`); raise-class case (malformed paraphrase document); key presence
  - Note (implement): one Python harness tests/evidence/entries/m4/equiv_m4.py plus m4/CMakeLists.txt (M1-M3 precedent) replaces test_m4_entries.cpp and equiv.cmake (reversible lead decision).
- [X] T012 [US1] Equivalence step in tests/evidence/entries/m4/equiv.cmake: P (old test's planted replies from a pinned fixture folder: old side via context shim, new side as a planted run folder with listing; RESAMPLES 1000 and one null case at 10000), class I (registered briefs parsed in dry mode; old side through a shim calling only `plan` and `validity.compare`, new side through `entry step --entry E42 --step pair-fields`; neither side's `analyze` runs, so no rate, interval or outcome is computed; only plan fields and statuses per pair compared), not_estimable (changed set file; failed probe), technical failure, not_run; register `research.r7_equiv_e42` (OK only on ok verdict plus FAIL_REGULAR_EXPRESSION) and `research.r7_equiv_e42_failing_verdict` (WILL_FAIL)
  - Note (implement): P from the old test's simulated studio on both sides (recorded listing on the new side); class I = pair-fields rows equal pairs.json rows; E42 has no D run here (BRIEFS frozen; research.r6_e42 keeps its bounded real run on the oracle).

## Phase 4: User Story 2 - E47 (P1)

**Independent test**: `research.r7_equiv_e47`.

- [X] T013 [US2] Implement E47 constants and `describe` (SONGS, SONG_DIR, CLASSES, SIZES, ARMS, PRIMARY, RESAMPLES, BOOT_SEED, ALPHA, RT_C05_1_BAR, BH_Q, MAPPING_PIN, DEVIATIONS verbatim; overridable SONGS, RESAMPLES) in tools/evidence/entries/e47.cpp
- [X] T014 [US2] Implement E47 analysis: coverage and skip reasons, mapping pin check against tests/r6/e47/frozen-mapping.json, per-song differences, raw.json via the C13 writer, Wilcoxon `p_greater` or sign test under `context.fallback_active`, test detail without p-value keys (fullmatch `p|p_\w+|\w+_p`), Hodges-Lehmann with percentile bootstrap, Wilcoxon MDE and unit text, arm table, per-class exact binomial raw p (NaN as null), per-size rates, mock carry-through, RT-C05-1, `clean()` of the whole result, outcome and reason, in tools/evidence/entries/e47.cpp
- [X] T015 [US2] Rewrite scripts/experiments/e47/analysis.py as a step list: catalog check, seed choice, one `critique counterfactual` call per song with exclusion handling, steps.json, `entry analyze --entry E47`; 50-120 lines
- [X] T016 [US2] Point tests/r6/e47/test_e47.py at the exported oracle (load path only); tests/r6/e47/frozen-mapping.json byte-unchanged
- [X] T017 [P] [US2] Tests in test_m4_entries.cpp: describe census; random-locator baseline as the exact per-pair expectation (pinned: song baseline = mean of pair baselines over scored primary pairs); raw rows for a failed song and a song without a scored pair; fallback uses the sign test; refusals; call-log cases; overrides; missing required key (`mapping_sha256`); raise-class case (pair without `class`); key presence
  - Note (implement): one Python harness tests/evidence/entries/m4/equiv_m4.py plus m4/CMakeLists.txt (M1-M3 precedent) replaces test_m4_entries.cpp and equiv.cmake (reversible lead decision).
- [X] T018 [US2] Equivalence step in equiv.cmake: D (two development MGL songs placed as main-01 and main-02 on a planted root, RESAMPLES 400), P (planted refused call; planted mapping mismatch), not_estimable (no command; no scored song), technical failure, not_run; register `research.r7_equiv_e47` and `research.r7_equiv_e47_failing_verdict` (WILL_FAIL); no estimate written into any report beyond the mechanical verdicts

## Phase 5: User Story 3 - Evidence (P2)

- [X] T019 [US3] Write docs/lab/engineering/rounds/round7/equivalence/e42.md and e47.md: oracle sha, inputs and classes (the E42 P use flagged for research's check), per-field verdicts, failure-path records, constants census, required-versus-optional key census with emitter citations, code-identity fields, proposed path-map rows (validity.py `plan_fields`/`compare` naming both `studio validity plan-fields` and the E42 analysis), and the X6 note on the plan's critique-set wording
- [X] T020 [US3] Source check for FR-001 and the 50-120 line bound for both scripts in test_m4_entries.cpp
- [X] T021 [US3] Run `freeze --check` and record its OK line in each report

## Phase 6: Polish

- [x] T022 `git merge main`, commit, one full Release ctest through the build token and the governance/docs subset (shared with MG-940 T029); report per feature (done 2026-12-07: final merge of main 6d7c42829; under the owner's targeted-test rule of 2026-12-07, which replaces the full agent run, ran r7_equiv_e* 15/15 after fixes (E47 D bound and recorded-hash planting, E51 refused-song reference), research.r6_* 52/52, governance 282/283, docs 48/48, evidence 15/15, theory 24/24; governance.r6_gate_workflow_resume fails only in its preflight probe (no compiler or Qt kit found in the test shell), a file this branch does not touch, listed for the lead)
  - Note (implement): Owner 2026-12-07 targeted-test rule replaces the full agent ctest.
- [X] T023 Confirm 0 unchecked checklist items in specs/941-*/checklists and no attribution line or home path in committed files and no test, fixture or script naming out/r6-holdout or its backup

## Dependencies

- T001 (MG-940 T001-T003) gates everything; T002-T006 before the stories; US1 and US2 independent; US3 after both.

## Parallel examples

- After T006: T007-T012 (E42) and T013-T018 (E47) in parallel; T011 and T017 are [P] test sections.

## Implementation strategy

- MVP: US2 (E47, fully D inputs) first; then US1 with the P/I split; then the reports.

## Phase 7: Convergence

- [X] T024 Capture real studio outputs of the E42 and E47 calls on D inputs into tests/evidence/entries/m4/fixtures/captures/ with a sha256 manifest, and add a key-presence check per FR-013 (missing)
  Note (2026-12-08, slot-1): done: condition9()/condition9_planted() in equiv_m4.py check every key e42.cpp and e47.cpp read against these captures (FR-013) and catch one planted missing key.
- [X] T025 Add one planted raise-class case per entry to research.r7_equiv_e42/e47 (a plan whose TEMPO is not a number; a counterfactual pair without `class`) showing the run fails with the old unit class per FR-015 (missing)
- [X] T026 Add the planted extra and reordered call cases to the M4 harness for E42 and E47 per FR-015/SC-003 call-log records (partial)
