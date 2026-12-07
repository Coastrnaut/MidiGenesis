# Tasks: Migrate E52 and E31 to the CLI with their equivalence proofs (MG-937)

**Input**: specs/937-mg-937-migrate-e52-e31-to-cli/ (plan.md, spec.md, research.md, data-model.md, contracts/)
**Prerequisites**: G1 (MG-907, MG-909) and the M1 entry command files (entry.cpp, recorded.cpp, raw-table port, canonjson writer) on main; MG-924, MG-928 and G7a already on main. Implementation starts only after `git merge main` brings G1 and M1.
**Tests**: required by the spec (FR-011, FR-012, SC-005).

## Phase 1: Setup

- [X] T001 Merge main, reconfigure (`cmake --preset windows-msvc-ninja`), record the oracle commit (last commit before scripts/experiments/e52 or e31 change) in specs/937-mg-937-migrate-e52-e31-to-cli/quickstart.md
- [X] T002 [P] Capture real envelopes on D inputs into tests/evidence/entries/e52/real/ (`--help`, `theory key --batch` for kk and temperley on two dev passages, the refused `as` batch call, the single `theory key` calls for the same passages, a `theory fixtures generate --split dev` listing) and tests/evidence/entries/e31/real/ (`auto album`, `auto log`, `album create`, `add-track`, `arc`, `relations`, `duplicates`, `links` on synthetic songs) with sha256 manifests (condition 9)

## Phase 2: Foundational

- [X] T003 Python-exact numerics for E52 in tools/evidence/entries/e52.cpp: CPython 3.12 `m_lgamma` (Lanczos) port, `upper_tail` (CRT log/log1p/exp, pySum, min 1.0) and `mde_binomial` (60-step bisection); use G7a binomialMde only if byte-equal on n 1..600 (research R4)
- [X] T004 Unit goldens in tests/evidence/entries/test_entries.cpp: upper_tail and mde_binomial values from the oracle Python for n in {1, 4, 24, 96, 576} and k at the critical value, written as constants; kappa on planted pairs (pe == 1 case included)

## Phase 3: User Story 1 - E52 as a short list of steps (P1)

**Goal**: E52 step list, `entry step --entry E52 --step passages` and `entry analyze --entry E52`. **Independent test**: 50-120 lines; source scan; dev-split run equals the old files.

- [X] T005 [US1] In tools/evidence/entries/e52.cpp: constants table (ESTIMATORS 5 with their options, LOCAL, SPLIT "test", PRIMARY_CLASS "K1", PRIMARY_BARS 8, BAR_P0 0.90, ALPHA 0.05, POWER 0.80, FOLLOW_BAR 0.10, CREDIT, RESAMPLES 10000, BOOT_SEED 20261203, LIMIT null, RAW_TABLE_NOT_REPRESENTABLE verbatim; overridable SPLIT, LIMIT, PRIMARY_BARS, RESAMPLES, FOLLOW_BAR) and describe; register E52
- [X] T006 [US1] `entry step --entry E52 --step passages` in tools/evidence/entries/e52.cpp: SPLIT dev lists committed `key-*`/`contra-*` files of tests/r6/theory/fixtures/dev (no group check); SPLIT test reads the listed `theory fixtures generate` output, groups by the generator's group field, compares set hashes with the frozen manifest and writes the mismatch to `context.problem`; then the old `passages` selection (sorted label files, kinds key/contradiction, LIMIT per (class, length)) into steps/passages.json and steps/key-inputs.json
- [X] T007 [US1] In tools/evidence/entries/e52.cpp rebuild rows from steps.json, the batch rows and the reference estimates: `as_key`, `product_key`, refused estimators and coverage in the old order (refusal line at the first passage after its earlier estimators' exclusions), row exit != 0 -> `P|NAME` "crash exit N", whole-call crash/timeout -> every passage of that estimator; baseline from the notes file; correct, tonic_correct, relation, follows_chord_map
- [X] T008 [US1] In tools/evidence/entries/e52.cpp compute accuracy cells (K4 by tonic), contradiction, partial credit, chord following by case, kappa (pair-coded clusters into clusterBootstrapCi, old local kappa), the two McNemar secondaries, shipped clear, length curve, baseline, counts, achieved, primary (Wilson, cluster bootstrap by variant with mean, upper_tail p, MDE and note) and outcome branches; write per-passage.jsonl (`json.dumps(sort_keys=True)` lines) and result.json with `clean`
- [X] T009 [US1] Rewrite scripts/experiments/e52/analysis.py as the step list (describe for SPLIT, `--help` check, fixtures generate for SPLIT test, passages step, one batch call per estimator in ESTIMATORS order, theory_reference per passage into steps.json, one `entry analyze`), 50-120 lines, imports theory_reference from scripts/experiments/theory_reference/, no network or process module
- [X] T010 [US1] Source check, batch-vs-single equality on dev passages, theory_reference sha256 pin and dev-split run cases for E52 in tests/evidence/entries/test_entries.cpp

## Phase 4: User Story 2 - E31 as a short list of steps (P1)

**Goal**: E31 step list, `entry step --entry E31 --step briefs` and `entry analyze --entry E31`. **Independent test**: 50-120 lines; synthetic-song run equals the old files.

- [X] T011 [US2] In tools/evidence/entries/e31.cpp: constants table (SONGS, SONG_IDS, ALBUMS 24, TRACKS 6, SEEDS_USED 3, RELATED, RELATED_SOURCE, ARMS, DIVERSITY_MARGIN 0.05, BLOCKER, LIMITATION, DEVIATIONS verbatim; overridable ALBUMS, SEEDS_USED) and describe; register E31
- [X] T012 [US2] `entry step --entry E31 --step briefs` in tools/evidence/entries/e31.cpp: `album_briefs` and `without_bible` exactly (song window, KEY/TEMPO regex semantics and defaults), steps/briefs.json, ID-A.json, ID-B.json, ID-C.json in Python `json.dumps` default layout, base.mgl text, sha256 listed
- [X] T013 [US2] In tools/evidence/entries/e31.cpp rebuild arm records from steps.json and recorded envelopes as `arm_a`, `arm_bc`, `links`, `share` (statuses, exclusion keys, refusals), then albums.json, coverage, conformance, orders, percentiles, evaluations, diversity record, blocker, raw table (M1 port), paired (sign test under fallback else exact Wilcoxon, HL), sensitivity, B-C/A-C/A-B.contour secondaries, MDE (power_wilcoxon, hi 5.0) and outcome branches; write the run files
- [X] T014 [US2] Rewrite scripts/experiments/e31/analysis.py as the step list (release-binaries check, briefs step, per brief and seed arm A and arms B/C calls with the old argv, temp names, early stops and `ctx.workspace_import`/`ctx.keep_song`, steps.json, one `entry analyze`), 50-120 lines
- [X] T015 [US2] Source check and synthetic-song run cases for E31 in tests/evidence/entries/test_entries.cpp; brief files byte-equal to the oracle's

## Phase 5: User Story 3 - Equivalence, constants and pinned behaviours (P1)

- [X] T016 [US3] Planted cases under tests/evidence/entries/e52/planted/ (no theory key, differing group on a planted manifest with a small plan, crashed row, reference refusal) and e31/planted/ (no auto album, no link command, crash, refusal)
- [X] T017 [US3] Equivalence steps in tests/evidence/entries/equiv_entry.cmake for E52 (D dev split with SPLIT dev, LIMIT 2, PRIMARY_BARS 4, RESAMPLES 200, FOLLOW_BAR 0.90 on both sides) and E31 (S synthetic songs at the main-set path of a planted root, ALBUMS 1, SEEDS_USED 1), compared by `mg_evidence equiv compare`; the test split only as the class I check (fixtures call plus passages step, no analyze); no absolute path in outputs
- [X] T018 [US3] Failure-path cases per entry (hash-mismatch recorded file, not_estimable, preflight not_run) plus the five recorded refusals and a planted extra and reordered call reported by the call-log check; E31's argv carry a per-run temporary folder (old `tempfile.mkdtemp`), so the call-log comparison maps that prefix to one placeholder before comparing (use the MG-909/M1 normalisation if present, else add it in the entry test with a divergence note)
- [X] T019 [US3] Describe census tests and override refusals for E52 and E31; result-with-overrides rejection
- [X] T020 [US3] Pinned tests: `as` probed once, refused, never scored (deviation-log row 33); `b_c_by_construction` true and B-C reported; related pairs left out of the primary and in the sensitivity; map each E52 and E31 T3 assertion to a new-code assertion
- [X] T021 [US3] Key-presence test over the real captures (keys in data-model.md)
- [X] T022 [US3] Point tests/r6/e52/test_e52.py and tests/r6/e31/test_e31.py at the oracle export (load-path-only diff); register `research.r7_equiv_e52` and `research.r7_equiv_e31` (timeout 900)
- [X] T022a [US3] Strict readers (FR-015): classify every studio-output key the entry C++ and the step list read as required or optional from the emitter source; list each optional key in the contract with its src file:line and omission condition and keep the old default exactly; a missing required key fails with exit 5 and a technical-failure record naming the key and recorded file; one planted missing-required-key case per entry (E52 and E31); the equivalence report classifies every old silent default (required = declared difference on planted input only; optional = default kept, cited)

## Phase 6: Polish

- [X] T023 Write docs/lab/engineering/rounds/round7/equivalence/e52.md and e31.md (oracle commit, inputs and classes, per-field verdicts, census, failure paths, the batch call map, theory_reference sha256, assertion map, proposed path-map rows); no S estimates, holdout content or absolute paths
- [X] T024 Run `freeze --check` and `ctest -R "^(research\.r7_equiv_e52|research\.r6_e52|research\.r7_equiv_e31|research\.r6_e31)$"` through the build token; tick tasks

## Dependencies

Setup -> Foundational (T003-T004) -> US1 (T005-T010) and US2 (T011-T015) in parallel -> US3 (T016-T022) -> Polish.

## Parallel examples

- T005-T010 (e52.cpp, e52 script) and T011-T015 (e31.cpp, e31 script) touch different files.
- T002 captures run while T003 is written.

## Implementation strategy

MVP = US1 (E52), then US2 (E31), then the proofs; old scripts stay in git history.

## Implementation revision (2026-12-07)

Tasks ticked as landed under the revision recorded in plan.md (reversible lead decisions): T006 and T012 (`entry
step`) became step-list input preparation (no subcommand, no `--root`); T007/T009 keep the per-passage `theory key`
calls (no batch call, no call map); T004, T010, T015-T020 and T022a are cases of the Python equivalence programs
tests/r6/e52/test_e52_entry.py (51 checks) and tests/r6/e31/test_e31_entry.py (49 checks) instead of
test_entries.cpp/equiv_entry.cmake: the numerics are proven by P and S equality with the oracle rather than by
separate goldens; T018 needs no temp-folder placeholder (the runner records only file names outside the root); T022
was the shared setup commit 28ac6f3b5 (old tests already load the oracle export, unchanged). Commits: fd7daf059,
b969cc7e8, 23e9fa0a7, b0e55ed88.

## Phase 7: Convergence

- [X] T025 Amend spec.md FR-001, FR-003 and FR-006 to the Implementation revision (per-passage `theory key` calls kept, briefs derived in the step list as input preparation) per FR-001/FR-003/FR-006 (contradicts)
- [X] T026 Amend spec.md FR-002 and FR-014 to the revision (test split materialised by the old builder in the step list; no class I generator check in this feature) per FR-002/FR-014 (contradicts)
- [X] T027 Record BAR_P0 (test only) among the E52 overridable constants in spec.md FR-010 per FR-010 (unrequested)
- [X] T028 Add a source assertion that the E52 step list loads the finder from scripts/experiments/theory_reference/theory_reference.py in tests/r6/e52/test_e52_entry.py per FR-004 (partial)
- [X] T029 Declare in spec.md FR-011 and equivalence/e52.md that the old unit assertions of old functions are covered by P/D equality of every result using them per FR-011 (partial)

T024 result (2026-12-07 18:35 EST): `freeze.py --check` frozen OK; ctest through the slot lock and a test token
(`--tests-from-file`, the `-R` alternation does not survive `cmd //c`): evidence.r7_oracle_wave2, research.r6_e52,
research.r6_e31, research.r7_equiv_e52 (60 s) and research.r7_equiv_e31 (669 s, timeout 900) passed, 5/5.
