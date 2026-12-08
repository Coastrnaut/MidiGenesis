# Track C equivalence report (Round 7, MG-962)

Report status: in-progress
Path-map commit: 1467907d82f5
Removal gate: MG-963..MG-965 may remove old Python once this report has a row for every entry, a hex path-map commit and a passing `governance.r7_equivalence_report` (every oracle is a git export, `mg_evidence equiv export --old-rev <rev>`, so a removal from the head loses no proof); the group is recorded `pass` only after the status is `complete` (research confirmed the path-map rows and committed the deviation-log rows).

This report consolidates the per-entry logs under [equivalence/](equivalence/) (MG-930..MG-949) and the
orchestration section [equivalence/orchestration.md](equivalence/orchestration.md) (MG-960, MG-961) for research's
check at merge (docs/lab/paper/v2/equivalence-checklist.md sections 1, 2, 4 and 5). It reruns no comparison: every
row copies the facts of its log at the named log commit; research compares rows with logs at merge.

Divergence note (2026-12-08): the report is written on main 23a10f5ba. MG-931 (E06) merged into main later the same day
(b79a2c0ca); its row was filled in from e06.md at 2d27b35b2 and its path-map rows appended. MG-932, MG-940..MG-944, MG-947..MG-949, MG-954, MG-956..MG-961 are merged or in flight but not
recorded; the rows copy their committed logs. Verdicts were set mechanically by the rules in "Verdict rules"; a
`deviation` here is condition 8 ("unproven means deviation", M-4 holds), not a different result: no log reports a
`different` field.

## Inputs and registration

- Inputs: every comparison ran only on D (development), S (synthetic, non-registered seeds), P (planted) and
  I-intermediate inputs (realised-note hashes, per-unit tables, parse and compile records of registered but unsealed
  inputs, never a statistic or outcome on them). Never registered mode, never the holdout, its backup or the sealed
  briefs. No log names the holdout folder path; this report names it nowhere.
- No estimate, interval, p value or outcome computed on S or I inputs is written here (condition 4). Where a log quotes
  a hand-run value on S inputs (E50), the row says only that the run was identical; the value stays in the log as not
  of record.
- Registration: frozen.json and every file it pins (claim-table-rules.md, multiplicity_registry.json, the entry texts
  of experiments-r6.md), docs/lab/paper/v2/deviation-log.md, docs/lab/paper/deviations.md, sealed.sha256 and
  v2/decision-rules.md are byte-unchanged by MG-962 (`git diff 23a10f5ba -- <those files>` is empty at the report's
  revision). `freeze --check` OK at the report's revision is among research's checks below.
- Condition 10: a required-key failure in a run of record means fix and rerun, never an exclusion.

## Verdict rules

A row is `pass` only when its log shows: 0 `different` fields; inputs only in D, S, P, I-intermediate; planted
failure-path cases covering at least `technical_failure` (a call crash, timeout or source fault) and `not_run` (the
analysis or run fails; runner not_run); a condition 10 key table with emitter citations (or a statement that the
entry reads no studio keys); a condition 5 old-raise map; every pinned behaviour of checklist section 2 named with its
evidence; and no "Not yet proven" or "Open" item. The Failure paths cell lists the kinds the log's planted cases cover
(same record old and new, or a declared difference seen only on planted inputs). Any gap makes the row `deviation`,
with the proposed deviation-log text under "Open items" (research writes the deviation-log row; the deviation log is a
registration file and engineering only proposes).

## Shared proofs

- **Statistics and draw order**: every R6-127 method an entry uses is reproduced by `studio stats` on the MG-721
  fixtures (MG-898..MG-905, all recorded pass; `governance.r6_stats_parity`); resampling uses the module's own
  generator and the first 1,000 resampling indices on an MG-721 fixture are pinned there. Every resampling entry row
  points here.
- **Generator independence**: research's inventory review I1 and I3; `governance.r7_generator_independence` (MG-927).
- **Pinned paths**: E02 notes-only segmentation equals `scripts/r6/e02/segment_notes.py` as named in the entry
  (MG-930, `studio analyze form-score`, MG-920; see the E02 row); E13 loader behaviour through `studio corpus
  census|read` (MG-947, loader section of equivalence/e13.md).
- **Condition (a) pinned behaviours**: E17 C14 (equivalence/e17.md, row deviation for T015), E39 C13 (row deviation:
  not named in the log), E43 version 1 manifest and `level_set_mismatch` (equivalence/e43.md P case and assertion map
  US2-2), E44 480 rows (row deviation: not stated in the log), E59 trivial controls byte-identical (equivalence/e59.md
  pinned behaviour 1).
- **Recording step (O10)**: each migrated entry's planted `recorded.*` cases (unlisted file, hash mismatch, other run,
  missing file, extra or reordered calls) give the MG-909 technical-failure records (per-entry logs, Failure records).

## Orchestration (summary of equivalence/orchestration.md, rows O1-O10)

| Row | Subject | Verdict |
|---|---|---|
| O1 | freeze check\|write, registry order and reuse keys | pass |
| O2 | run-all and its journal | pass |
| O3 | preflight checks and result validation | pass |
| O4 | operator transcript verify and replay, secret-argument refusal | pass |
| O5 | reproducibility lint and the wording lint | pass |
| O6 | bundle write\|verify and selfcheck | pass |
| O7 | clean-room compare and reproduce | pass |
| O8 | release assemble\|check, lineage, claims tables and drift | pass |
| O9 | thin wrappers | pending (MG-961's skill paths and per-code cases match; MG-963/964 add the wrapper proof) |
| O10 | recording step (MG-909, every migration, MG-951) | per entry: see "Shared proofs" and each row |

The section file is the source; its status line is copied by the check. O9 is pending until MG-963 and MG-964 add the wrapper proof.

## Entries

| Entry | Features | Log | Log commit | Inputs (classes) | Identical | Tolerance | Different | Failure paths | Pinned tests | Realise | Verdict |
|---|---|---|---|---|---|---|---|---|---|---|---|
| E01 | MG-939 | equivalence/e01.md | f0b876384 | D, S, P | 2 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e01, research.r6_e01, evidence.r7_oracle_e01 | n/a | pass |
| E02 | MG-930 | equivalence/e02.md | 99cea0db1 | S, I-intermediate, P | 6 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e02, research.r6_e02, research.r6_e02_dry_run, research.r7_helpers ... | n/a | pass |
| E03 | MG-938 | equivalence/e03.md | f0b876384 | D, S, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e03, research.r6_e03, evidence.r7_oracle_e03 | n/a | pass (research check 2026-12-08, 7528259ff: D1 closed in the log) |
| E04 | MG-943 | equivalence/e04.md | 32609b617 | P, D | 4 | 0 | 0 | technical_failure, not_run, refused | research.r7_equiv_e04, research.r6_e04, research.r6_e32, evidence.r7_oracle_e04 ... | n/a | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D2; appended 643e27ab7) |
| E05 | MG-945 | equivalence/e05.md | f3fe6d5a5 | D, S, P | 5 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e05, research.r7_equiv_e05_failing_verdict, research.r6_e05, evidence.r7_oracle_e05 | n/a | pass |
| E06 | MG-931 | equivalence/e06.md | 2d27b35b2 | P, S | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e06, research.r7_equiv_e06_failing_verdict, research.r6_e06, evidence.r7_oracle_e06 | n/a | pass (research check 2026-12-08, 7528259ff: D27 closed in the log) |
| E07 | MG-939 | equivalence/e07.md | f0b876384 | D, S, P | 3 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e07, research.r6_e07, evidence.r7_oracle_e07 | n/a | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D3; appended 643e27ab7) |
| E08 | MG-945 | equivalence/e08.md | ec08b4ba8 | P, S | 5 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e08, research.r7_equiv_e08_failing_verdict, research.r6_e08, evidence.r7_oracle_e08 | n/a | pass (research check 2026-12-08, 7528259ff: D4 closed in the log) |
| E09 | MG-946 | equivalence/e09.md | f3fe6d5a5 | S, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e09, research.r7_equiv_e09_failing_verdict, research.r6_e09, evidence.r7_oracle_e09 | n/a | pass |
| E10 | MG-946 | equivalence/e10.md | f3fe6d5a5 | S, P | 6 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e10, research.r7_equiv_e10_failing_verdict, research.r6_e10, evidence.r7_oracle_e10 | n/a | pass |
| E11 | MG-946 | equivalence/e11.md | f3fe6d5a5 | S, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e11, research.r7_equiv_e11_failing_verdict, research.r6_e11, evidence.r7_oracle_e11 | n/a | pass |
| E13 | MG-947 | equivalence/e13.md | 65c5c7493 | I-intermediate, S, P | 2 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e13, research.r6_e13, research.r6_e13_loader_parity | n/a | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D5; appended 643e27ab7) |
| E14 | MG-947 | equivalence/e14.md | 7a2c44746 | S, P | 3 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e14, research.r6_e14 | n/a | pass (research check 2026-12-08, 7528259ff: D6 closed in the log) |
| E15 | MG-948 | equivalence/e15.md | 346fe6c11 | D, P | 4 | 0 | 0 | technical_failure, not_run, refused | research.r7_equiv_e15, research.r6_e15, research.r6_e15_entry_1..4 | n/a | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D7; appended 643e27ab7) |
| E17 | MG-932 | equivalence/e17.md | b1f9ac790 | D, S, P | 5 | 0 | 0 | technical_failure, not_run, not_estimable | research.r7_equiv_e17, research.r6_e17, evidence.r7_oracle_e17 | identical | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D8; appended 643e27ab7) |
| E26 | MG-948 | equivalence/e26.md | 7a2c44746 | D, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable | research.r7_equiv_e26, research.r6_e26, evidence.r7_oracle_wave7 | n/a | pass |
| E29 | MG-933 | equivalence/e29.md | cf73d7a7c | D, S, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e29, research.r6_e29, research.r6_e29_dry_run, evidence.r7_oracle_e29 | n/a | pass |
| E31 | MG-937 | equivalence/e31.md | be00b2c31 | S, P | 3 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e31, research.r6_e31, evidence.r7_oracle_wave2 | n/a | pass (research check 2026-12-08, 7528259ff: D9 closed in the log) |
| E32 | MG-942 | equivalence/e32.md | 32609b617 | D, P | 4 | 0 | 0 | technical_failure, not_run, refused | research.r7_equiv_e32, research.r6_e32, evidence.r7_oracle_e32 | n/a | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D10; appended 643e27ab7) |
| E34 | MG-949 | equivalence/e34.md | bb4ffe063 | S, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e34, research.r7_equiv_e34_failing_verdict, research.r6_e34, evidence.r7_oracle_m8 | n/a | pass |
| E35 | MG-949 | equivalence/e35.md | c9249abbb | S, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e35, research.r7_equiv_e35_failing_verdict, research.r6_e35, evidence.r7_oracle_m8 | n/a | pass |
| E36 | MG-949 | equivalence/e36.md | c1c244785 | P, S | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e36, research.r7_equiv_e36_failing_verdict, research.r6_e36, evidence.r7_oracle_m8 | n/a | pass |
| E39 | MG-942 | equivalence/e39.md | d754d2101 | S | 3 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e39, research.r6_e39, evidence.r7_oracle_e39 | n/a | pass (research check 2026-12-08, 7528259ff: D11 closed in the log) |
| E41 | MG-949 | equivalence/e41.md | aab571e1d | P, I-intermediate, S | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e41, research.r7_equiv_e41_failing_verdict, research.r6_e41, evidence.r7_oracle_m8 | n/a | pass |
| E42 | MG-941 | equivalence/e42.md | 32609b617 | P, I-intermediate | 5 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e42, research.r7_equiv_e42_failing_verdict, research.r6_e42, evidence.r7_oracle_e42 | n/a | pass (research check 2026-12-08, 7528259ff: D12 closed in the log) |
| E43 | MG-935 | equivalence/e43.md | e78ff5677 | P, D, S | 5 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e43, research.r6_e43, research.r7_helpers, evidence.r7_oracle_wave2 | n/a | pass (research check 2026-12-08, 7528259ff: D13 closed in the log) |
| E44 | MG-939 | equivalence/e44.md | f0b876384 | D, S, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e44, research.r6_e44, evidence.r7_oracle_e44 | identical | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D14; appended 643e27ab7) |
| E46 | MG-949 | equivalence/e46.md | fdb492417 | P, D | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e46, research.r7_equiv_e46_failing_verdict, research.r6_e46, evidence.r7_oracle_m8 | n/a | pass |
| E47 | MG-941 | equivalence/e47.md | 32609b617 | P, D | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e47, research.r7_equiv_e47_failing_verdict, research.r6_e47, evidence.r7_oracle_e47 | n/a | pass |
| E48 | MG-940 | equivalence/e48.md | 32609b617 | P, D | 5 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e48, research.r7_equiv_e48_failing_verdict, research.r6_e48, evidence.r7_oracle_e48 | n/a | pass (research check 2026-12-08, 7528259ff: D15 closed in the log) |
| E49 | MG-940 | equivalence/e49.md | 32609b617 | P, D | 5 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e49, research.r7_equiv_e49_failing_verdict, research.r6_e49, evidence.r7_oracle_e49 | n/a | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D16; appended 643e27ab7) |
| E50 | MG-943 | equivalence/e50.md | c237b0307 | P, S | 5 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e50, research.r6_e50, evidence.r7_oracle_e50 | n/a | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D17; appended 643e27ab7) |
| E51 | MG-940 | equivalence/e51.md | 32609b617 | D, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e51, research.r7_equiv_e51_failing_verdict, research.r6_e51, evidence.r7_oracle_e51 | n/a | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D18; appended 643e27ab7) |
| E52 | MG-937 | equivalence/e52.md | de64ad037 | D, S, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e52, research.r6_e52, evidence.r7_oracle_wave2 | n/a | pass (research check 2026-12-08, 7528259ff: D19 closed in the log) |
| E56 | MG-944 | equivalence/e56.md | 32609b617 | P, D, I-intermediate | 5 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e56, research.r6_e56, evidence.r7_oracle_e56 | identical | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D20; appended 643e27ab7) |
| E57 | MG-936 | equivalence/e57.md | 5059fac07 | P, S | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e57, research.r6_e57, evidence.r7_oracle_wave2 | identical | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D21; appended 643e27ab7) |
| E58 | MG-944 | equivalence/e58.md | 32609b617 | P, D, I-intermediate | 5 | 0 | 0 | technical_failure, not_run, refused | research.r7_equiv_e58, research.r6_e58, evidence.r7_oracle_e58 | identical | deviation (deviation-log: 2026-12-08 Track C row, deviations.md item 26, D22; appended 643e27ab7) |
| E59 | MG-934 | equivalence/e59.md | f2c422deb | D, S, I-intermediate, P | 6 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e59, research.r6_e59, evidence.r7_oracle_e59, cli.r6_studio_analyze_composite | identical | pass |
| E60 | MG-947 | equivalence/e60.md | 7a2c44746 | P, S | 3 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e60, research.r6_e60, evidence.r7_oracle_wave7 | n/a | pass (research check 2026-12-08, 7528259ff: D23 closed in the log) |
| E63 | MG-936 | equivalence/e63.md | 9669cef1e | D, S, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e63, research.r6_e63, evidence.r7_oracle_wave2 | identical | pass (research check 2026-12-08, 7528259ff: D24 closed in the log) |
| E64 | MG-938 | equivalence/e64.md | f0b876384 | D, S, P | 4 | 0 | 0 | technical_failure, not_run, refused | research.r7_equiv_e64, research.r6_e64, evidence.r7_oracle_e64 | n/a | pass (research check 2026-12-08, 7528259ff: D25 closed in the log) |
| E65 | MG-949 | equivalence/e65.md | 9902d664c | D, P | 4 | 0 | 0 | technical_failure, not_run, not_estimable, refused | research.r7_equiv_e65, research.r7_equiv_e65_failing_verdict, research.r6_e65, evidence.r7_oracle_m8 | identical | pass (research check 2026-12-08, 7528259ff: D26 closed in the log) |

### E01 details

- **Inputs**: D: one engine directory with tests/fixtures/mgl/genres pop.mgl, rock.mgl as main-01/02, N_SEEDS 1, runner dry-run seeds, slot binaries via --dev-bin; S: a synthetic pop-template plan (seed 7) planted beside them; P: planted run folders from real snapshot, smf diff --what events, reproduce and metrics captures
- **Compared**: result.json minus overrides, manifest input keys and hashes minus scripts_r6_sha256, mismatches.json, hashes-release/core-release/fp-fast-probe.tsv byte for byte, songs/index.csv, MG-909 call log (excluded or new-only rows: 1)
- **Float order**: none
- **Silent defaults**: Silent defaults of the old script (condition 10): 5 rows, 2 required, 1 optional, plus 1 required-on-success row (reproduce build; failed call keeps 'unknown') and 1 internal row (emitter file:line not cited)
- **Raise map**: e07.md Raise parity row for E01: a failing smf diff --what events -> entry.validation.smf_diff exit 5 -> runner not_run (planted); missing result.output -> exit 5 entry.validation.missing_key (Failure records, condition 10)
- **Pinned behaviours**: identity census across runs and the two configurations: Per-field verdicts (D/S) (mismatches.json and the three hashes-<config>.tsv byte-identical; identity from snapshot result.output.sha256) and Failure records (P) (planted core-release difference, crash, no core-release binaries); research.r7_equiv_e01
- **Revisions**: old dfef02cdb, new log commit f0b876384
- **Realise**: n/a
- **Notes**: Call log row is declared: old calls plus one studio smf diff --what events per compared pair. Lead decisions: Python harness (tests/r6/e01/test_e01_entry.py) instead of test_m3.cpp; attempts.jsonl not compared; no stats_calls emitted.

### E02 details

- **Inputs**: S: 3 development songs (genres pop, rock, trap) planted as main-01..03 with planted sidecars, development seeds 11 and 12; I-intermediate: the 24 R6-004 songs as 120 studio mgl ablate outputs (5 kinds) and 24 studio analyze form-score results on the recorded seed-20261203 realisations (plans, boundaries and labels only, no score); P: planted recorded runs (steps.json plus a planted MG-909 listing for one S3 unit)
- **Compared**: result.json (every field), manifest seeds/outcome/exit_code/raw_tables/*_sha256 (minus analysis_sha256, scripts_r6_sha256), realisations.json, raw.json, pairs.json, offtarget.json, redteam.json byte for byte, ablations.json plans and the 15 ablated plans, attempts.jsonl stats and exclusion lines, songs/index.csv, MG-909 call log (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read: required or optional (condition 10, emitter citations): 11 key rows (plus one none-read row for reproduce/snapshot), 11 required, 0 optional (emitter file:line cited)
- **Raise map**: Failure records (P): condition 5 sidecar key mode outside the nine modes: old key_met KeyError -> runner not_run; new exit 5 entry.validation.key_mode -> runner not_run (same class: the run, no exclusion)
- **Pinned behaviours**: ablation kinds as registered and FOLLOW HARMONY not ablated: Pinned behaviours 1 (class I: every plan equals the oracle's rewrites); notes-only segmentation equal to segment_notes.py: Pinned behaviours 2 (class I: boundaries and labels equal the oracle's segment); plus RT-C17-1 swap via lab perturb (Pinned behaviours 3); research.r7_equiv_e02
- **Revisions**: old d95a6d4e2, new log commit (branch feat/mg-930-934-migration-wave1, merge commit on main)
- **Realise**: n/a
- **Notes**: Checklist lists D, I; the log runs S (dev songs) plus I and P. Declared: call log adds mgl ablate, analyze form-score and lab perturb calls; missing studio keys now exit 5 where the old script read defaults (planted only). Real captures pinned in tests/evidence/entries/e02/real/.

### E03 details

- **Inputs**: D: tests/fixtures/mgl/genres/rock.mgl planted as a main song; S: a synthetic pop-template plan (seed 7) planted beside it, development seeds 11 and 12, 3 levels per parameter, CROSS (0.0, 1.0); P: planted run folders (steps.json plus planted MG-909 listings built from real captures in tests/evidence/entries/m3/real/)
- **Compared**: result.json minus overrides, manifest input keys and hashes minus scripts_r6_sha256, per-song.json byte for byte, songs/index.csv (edited plan.mgl and SMFs by sha256), MG-909 call log (excluded or new-only rows: 3)
- **Float order**: none
- **Silent defaults**: Silent defaults of the old script (condition 10): 3 rows, 2 required, 0 optional, 1 internal value (emitter file:line not cited)
- **Raise map**: Failure records (P): plan set or smf dump fails -> exit 5 entry.validation.plan_set / entry.validation.smf_dump -> runner not_run; old edited and parsed in process and could not fail this way (new path, condition 5)
- **Pinned behaviours**: ENERGY tests on non-R6-004 fixtures (deviation-log row 38): not addressed by name in the log; its inputs are development fixtures only (rock.mgl and a synthetic plan), no ENERGY or MG-894 fixture is named
- **Revisions**: old dfef02cdb, new log commit f0b876384
- **Realise**: n/a
- **Notes**: Checklist names D (non-R6-004 ENERGY fixtures, MG-894) and S; the log does not mention ENERGY fixtures. Call log declared: plan set per old in-process edit and smf dump --notes per realised file. Lead decision: plan.mgl written with write_text (CRLF) so hashes stay unchanged. Deviation reasons: pinned behaviour "ENERGY tests on non-R6-004 fixtures" (deviation-log row 38) is not named in the log.

### E04 details

- **Inputs**: P: the old test's simulator (catalog, planted plant/detect/screen answers, crashes, C36 refusals, flagged negatives, MG-286 source c planted corpus answers) on a planted root with dev songs (pop, rock, trap) placed as main-01..24; D: the real midigenesis_ws (slot Release build) on a planted root with dev songs, BRIEFS main-02 and main-13, transforms transpose and fragment, levels 1 and 2
- **Compared**: result (minus overrides), cases.json and cases/** bytes, exclusion records in order, check lines, studio argv sequence (run folder normalised), number of studio calls (D) (excluded or new-only rows: 4)
- **Float order**: none (result compared JSON-equal, exact on floats)
- **Silent defaults**: missing (no condition 10 table in the log; keys and classes are in specs/943-mg-943-migrate-e50-e04-to-cli/research.md S7; Failure records name 4 required keys and 2 optional ones)
- **Raise map**: Condition 9 captures and the R8 hook: planted raise in the oracle (stats.cluster_mean_t) and the __raise test-mode hook -> same exception type and same not_run 'analysis_error: <type>' record through the runner; Failure records: a raising statistic is not reachable on these inputs (runner end checked in research.r7_equiv_e32); missing required keys: old default or KeyError -> exit 5 entry.validation.missing_key
- **Pinned behaviours**: 2 refused plantings excluded from the primary, counted as misses in the sensitivity: P case 'two refused plantings (C36 listing and the 672-denominator sensitivity)' and Failure records row 'planting refused ... listed in refused_plantings and counted as a miss in the sensitivity'; research.r7_equiv_e04
- **Revisions**: old 99dda71f1, new log commit 32609b617
- **Realise**: n/a
- **Notes**: Oracle is a later main (after chore C36) than the group's 19d282eb1. Excluded/declared rows: extra declared corpus read call, steps.json/plan.json new run files, overrides, new cluster_bootstraps/stats lines. inputs_read added later (2026-12-08 section) despite the earlier design note saying it was not added; MG-909 refusals are exit 7, no technical-failure record. Deviation reasons: not yet proven: D with every song, transform and level is not run by the CTest (too many real studio calls); bounded D run and P cases cover every branch; proposed follow-up: one manual run; condition 10: no key table with emitter citations in the log.

### E05 details

- **Inputs**: D: generator input construction on the 24 planted dev songs (pop, rock, rnb, lofi_hiphop, trap) and synthetic pop-template plans (non-registered seeds), registered and shifted item formulas, no studio call; S: the 24 planted songs with PER_CLASS 2 and the test-only SEED_SHIFT through the slot's real studio plan lint and plan apply --replace --dry-run; P: planted studio replies (PER_CLASS 6) covering correct, false pass, false reject, invisible patch, internal reject, timeout, crashes, missing plan lint, no invalid item, class applying to no song
- **Compared**: entry step items vs oracle make_items (id, class, label, song, seed, sha256, item file bytes); result.json minus overrides, items.json, per-class.json, item files byte for byte, exclusions, MG-909 call log; recorded replies byte for byte (P) (excluded or new-only rows: 1)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 9 on real captures, condition 10 class): 4 rows, 1 required, 2 optional, 1 exit-code row (emitter file:line cited)
- **Raise map**: Failure records (P): a class applying to no song: old make_items RuntimeError (the run) -> new entry step exit 5 entry.validation.class_not_applicable, step list raises, runner records a run technical failure (same unit: the run)
- **Pinned behaviours**: class list and item generator as registered: D generator row (18 of 18 classes, item files byte-identical) and Constants census (CLASSES equal the oracle's 18 pairs in order); SEED_SHIFT test-mode override refused in registered mode and written into result and manifest: Constants census (overridable PER_CLASS and SEED_SHIFT only, SEED_SHIFT 0), Failure records (overrides in registered mode exit 7, check-result rejects), result.json overrides new only; e08.md Runner path says the other entries show overrides in result.json and manifest.json
- **Revisions**: old e1684be90, new log commit f3fe6d5a5
- **Realise**: n/a
- **Notes**: Checklist lists S only; the log adds D (generator construction only) and P. Declared difference: missing result.commands on exit-0 catalog now exit 5 (old read empty catalog). Freeze check frozen: OK.

### E06 details

- **Inputs**: P: the planted studio and MCP host of equiv_e06.py in 12 scenarios (all-commit, all-commit-n30, fifth-refused, lost-concurrent, disjoint-refused, refusal-codes, missing-command, lock-crash, snapshot-crash, mcp-timeout, import-refused, tampered cases.json); S: 8 pairs (both principals, every condition) on development songs and synthetic plans, real midigenesis_ws and midigenesis_ws_mcp of the slot build
- **Compared**: result.json minus overrides, cases.json and cases-result.json byte for byte, exclusions, technical failures, MCP attempt lines, MG-909 call log and recorded replies (S: fresh revision ids and MCP answer hashes blanked) (excluded or new-only rows: 2, `overrides` and the declared first call `lab lock-cases`)
- **Float order**: none
- **Silent defaults**: condition 10 table with emitter citations: 12 rows (required: `--help` commands ids, snapshot `output.sha256`, meter fields, track ids, chord fields, MCP `song.read` revision_token and score; the rest optional with the old defaults kept)
- **Raise map**: e06.md addendum D27 (old analysis: no raise or handler; new records cited); not_run planted case tests/r6/e06/test_e06.cpp:631-635 (E06-C5, e06.md addendum 2026-12-08, research check 7528259ff)
- **Pinned behaviours**: lock-case geometry (path-map row 1, pinned geometry in research.r7_equiv_e06); CLI and MCP principals both exercised (S: 8 pairs, both principals); refusal classes (P scenario refusal-codes)
- **Revisions**: old b59717922, new log commit 2d27b35b2
- **Realise**: n/a
- **Notes**: Declared differences on planted inputs only: a changed snapshot file gives `recorded.hash_mismatch`; a missing required key gives exit 5 `entry.validation.missing_key`; a failed `lab lock-cases` call has a new failure reason. Filled in on 2026-12-08 after MG-931 merged into main (b79a2c0ca). Deviation reasons: condition 6: the Failure records name no `not_run` case (the missing-key exit 5 case does not state the run outcome); condition 5: no old-raise map in the log.

### E07 details

- **Inputs**: D: one engine directory with pop.mgl and rock.mgl as main-01/02, seed 20261203, recorded sources absent; S: a synthetic plan (seed 7) planted beside them; P: planted runs from real export, snapshot and smf diff --what notes captures, plus four planted malformed copies for reader parity
- **Compared**: result.json minus overrides, manifest input keys and hashes minus scripts_r6_sha256, units.json and roundtrip-paths.json byte for byte, describe deviations, songs/index.csv, MG-909 call log (excluded or new-only rows: 1)
- **Float order**: none
- **Silent defaults**: Silent defaults of the old script (condition 10): 3 rows, 1 required, 0 optional, 1 moved into studio smf diff --drop-report, 1 internal (emitter file:line not cited)
- **Raise map**: Raise parity (condition 5, T031): truncated track IndexError -> runner not_run vs smf diff exit 5 -> entry.validation.smf_diff exit 5 -> not_run; export_report.json JSONDecodeError -> not_run vs smf diff --drop-report non-zero -> exit 5 -> not_run; E01 smf.first_difference unreadable file vs failing smf diff --what events -> exit 5 -> not_run (planted); E44 required KeyError -> not_run vs exit 5 entry.validation.missing_key -> not_run; not_run reason names RuntimeError instead of the old exception type
- **Pinned behaviours**: export roundtrip census: Per-field verdicts (D/S) (units.json, roundtrip-paths.json byte-identical), Failure records (P) (unreported vs reported loss), Reader parity (FR-020, T030; e07_reader_parity in tests/r6/e07/test_e07_entry.py); research.r7_equiv_e07
- **Revisions**: old dfef02cdb, new log commit f0b876384
- **Realise**: n/a
- **Notes**: Call log declared: one smf diff --what notes [--drop-report] per re-imported unit. Recorded-plan selection keeps the R6-220 loader corpus.py in the step list (research K5). Raise-parity table also covers E01 and E44. Deviation reasons: not yet proven: Rule-driven reader differences awaiting research sign-off: wrong chunk length and a data byte without running status at a track start are refused by the studio reader (exit 5, run not_run) where the old reader counted lost notes or accepted; planted only, studio never writes such files.

### E08 details

- **Inputs**: P: the old test's simulated workspace store as a planted studio for both sides with a deterministic clock (calibration and histories with no loss, planted losses, half-present write, refused reopen, missed kills, crashes, missing commands, incomplete calibration, no workspace_import, planted n/k cases for the binomial methods) on dev songs and synthetic plans planted as main-01..24 with non-registered seeds; S: a bounded real run (3 calibration, 6 histories) on the slot's real midigenesis_ws with real process kills, replayed to the old module
- **Compared**: result.json minus overrides, histories.json byte for byte, exclusions, MG-909 call log (argv, order, count, exit, timeout-derived kills), recorded replies byte for byte, clock-reading counts in the S replay (excluded or new-only rows: 1)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 9 on real captures, condition 10 class): 5 rows, 3 required, 1 optional, 1 exit-code row (emitter file:line cited)
- **Raise map**: missing (no condition 5 raise case listed; missing result.content_hash on exit-0 revision show: old read None -> exit 5 entry.validation.missing_key, condition 10)
- **Pinned behaviours**: kill points as registered: Per-field verdicts 'kill points' row (history scripts in steps.json equal the oracle's script(); moments equal through the replay); no-resend on recovery: Per-field verdicts 'no-resend' row (after every stop only info and revision show); research.r7_equiv_e08
- **Revisions**: old e1684be90, new log commit ec08b4ba8
- **Realise**: n/a
- **Notes**: identical count excludes the 'no-resend' row (a property check, not an identity verdict). MG-909 recorded-input failures are exit 7 refusals (no technical-failure record). FR-010 divergence: workspace import is a runner setup step; Runner path: at one history the unchanged runner refuses the result (invalid_result: primary.mde missing) and writes no overrides. Checklist lists S only; log is P plus a bounded S replay. Deviation reasons: condition 5: no old-raise map in the log.

### E09 details

- **Inputs**: S: 3 planted dev songs/synthetic plans (main-01..03), development seeds 11 and 12, the slot's real lab rank --ranker composite --compile-seed and metrics --seeds; P: planted replies over 6 briefs and seeds 11..14 (brief-dominated, seed-dominated, crashed rank and metrics calls, missing score, all scores equal, no metrics in catalog, unreadable source song)
- **Compared**: result.json minus overrides, per-metric.json and pool/*.mgl byte for byte, exclusions, MG-909 call log, recorded replies byte for byte (P) (excluded or new-only rows: 0)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 9 on real captures, condition 10 class): 4 rows, 4 required, 0 optional (emitter file:line cited)
- **Raise map**: Failure records (P): unreadable source song: old pool copy raised -> run technical failure; new pool copy raises in the step list -> run technical failure (same)
- **Pinned behaviours**: seed list handling: Per-field verdicts MG-909 call log row (per seed one composite rank call in SEEDS order, then one metrics call per brief), Constants census (SEEDS equal the oracle, overridable), Failure records (rank timeout/crash excludes every brief of that seed); research.r7_equiv_e09
- **Revisions**: old e1684be90, new log commit f3fe6d5a5
- **Realise**: n/a
- **Notes**: overrides excluded by name inside the result.json row (no separate row). Declared difference: missing ranking.order[].score or result.values on exit-0 now exit 5 (old read None / {}).

### E10 details

- **Inputs**: S: 2 dev songs planted with synthetic sidecars (varied genres, keys and metres), seed 11, the slot's real legacy midigenesis campaign --guard on\|off for the four arms and real adherence --score; P: planted campaign results and adherence replies (exploiting arms, equal arms, missing job result, crashed adherence, unknown composite, generations mismatch, crashed start campaign, no adherence, legacy help without --guard, sidecar without key)
- **Compared**: result.json minus overrides, campaigns/start, random, unguarded, guarded.json, cells.json and raw.json byte for byte, songs/index.csv (kept best.mid), exclusions, MG-909 call log, evaluation budget per configuration, recorded replies byte for byte (P) (excluded or new-only rows: 0)
- **Float order**: none
- **Silent defaults**: Keys read (condition 9 on real captures, condition 10 class): 5 rows, 3 required, 1 optional, 1 substring-test row (emitter file:line cited; legacy help cites src/cli/main.cpp usage without a line)
- **Raise map**: Failure records (P): sidecar without key: old KeyError (the run) -> new entry step --step campaigns fails, step list raises, run technical failure (same unit: the run)
- **Pinned behaviours**: random-search arm budget equality: Per-field verdicts 'evaluation budget' row (population + generations x (population - survivors) from every written configuration and from describe) and Constants census (ARMS evolution, guard and generations equal the old arm table); research.r7_equiv_e10
- **Revisions**: old e1684be90, new log commit f3fe6d5a5
- **Realise**: n/a
- **Notes**: identical count excludes the 'evaluation budget' row (an equality check of configuration values). FR-012 divergence: legacy --help and campaign exits kept in steps.json; job result.json files read from the run folder without a listed sha256. Checklist lists D, I; the log runs S and P.

### E11 details

- **Inputs**: S: 2 dev songs planted as main-01/02 with synthetic sidecars, POOL_SIZE 3, a non-registered SEED_BASE, the slot's real adherence --input and lab rank --pool --ranker for the four rankers; P: planted replies, POOL_SIZE 6 (census, paper figures absent/differing/agreeing, crashed cell, empty order, crashed adherence, reply without objectives, without missing_objectives, unknown sense, no lab rank)
- **Compared**: result.json minus overrides, every pools/*/pool.json byte for byte, exclusions, MG-909 call log, recorded replies byte for byte (P) (excluded or new-only rows: 0)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 9 on real captures, condition 10 class): 7 rows, 6 required, 1 optional (emitter file:line cited)
- **Raise map**: Failure records (P): no objectives key (C29) and no missing_objectives key: old KeyError -> new exit 5 entry.validation.missing_key, run technical failure; unknown sense: old KeyError -> new exit 1 entry.analysis_error, run technical failure
- **Pinned behaviours**: four rankers over each pool: Per-field verdicts MG-909 call log row (per pool one adherence call, then exactly four rank calls in RANKERS order) and Constants census (RANKERS 4, in order); research.r7_equiv_e11
- **Revisions**: old e1684be90, new log commit f3fe6d5a5
- **Realise**: n/a
- **Notes**: identical count excludes the prompt_attributes row (a property check: named by no step, steps.json or argv). Oracle already contains chores C28 and C29. Declared difference: missing result.ranking or order[].values on exit-0 now exit 5.

### E13 details

- **Inputs**: I-intermediate: loader census counts per source, provider and call class plus manifest hashes on the recorded corpus (open, not run); S: the old test's synthetic recorded corpus (MG-286 cell/wire, MG-375 wire-tree, MG-642 stage shapes) and the committed mock audit, also through real binaries dry on a planted root; P: planted cases on the synthetic corpus (absent sources, audit export crash/timeout/no calls, paper figures that differ and that match)
- **Compared**: result.json (primary, secondary, census_parity, cost table, audit, paper comparison, outcome), run files, exclusions, checks census_parity and recorded_sources, MG-909 call log (equiv compare --class S on the dry run) (excluded or new-only rows: 1)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 3 key groups (corpus census result counts; corpus read result.records kind/provider/model/class/stop_reasons/millis/usd/tokens; audit export result.calls AUDIT_FIELDS), 0 required, 0 optional stated (emitter file:line not cited)
- **Raise map**: Failure records: corpus census or read call failed or refused: old loader raised -> new exit 5 entry.validation.corpus, run ends not_run
- **Pinned behaviours**: Checklist: scripts/r6/corpus/loader.py behaviour as named in the entry -> Loader section (path map): loader read through studio corpus census\|read (MG-913, ported byte for byte), both loader paths exercised (oracle loader in S/P cases, real CLI in the dry run); census parity per source pinned (census_parity field); research.r6_e13_loader_parity keeps running on the oracle export; I-class recorded census check open
- **Revisions**: old 99dda71f1, new log commit 65c5c7493
- **Realise**: n/a
- **Notes**: Per record: result.json identical, checks identical, run files and exclusions identical; MG-909 call log different by exactly the two declared studio corpus calls (declared difference). Class I record: not run (open). No-binaries runs have no new counterpart (research Y8). Deviation reasons: not yet proven: I-class census-count check on the recorded corpus not run: the recorded MG-286/375/642 sources are being regenerated (deviation item 23); to run through studio corpus census on the recorded root, comparing per-source call counts and manifest hashes only.

### E14 details

- **Inputs**: S: real binaries dry run bounded to REPEATS 1 (oracle text edited, new side test override); P: the old test's simulated studio and mock schedules: 21 documented cells, form failure, wrong label, automatic resend (also after timeout), wrong terminal state, flaky cell, dropped terminal_state key, crash, no retry-policy parameter, no provider command, run manifests through --out
- **Compared**: result.json (minus overrides), schedules/e14-<fault>.json, run files (inputs/ copies left out), exclusions, checks, MG-909 call log; mock schedule path compared with old root rebased onto new (excluded or new-only rows: 1)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 9 keys named (studio --help commands/params_schema/examples; run manifest provider_class, terminal_state, label, attempts, budget_reserved, error codes), 0 required, 0 optional stated, 'read as the old script read them' (emitter file:line not cited)
- **Raise map**: missing
- **Pinned behaviours**: Checklist: the 21 fault cells plus the 10-repeat determinism check -> Assertion map: both compared as part of the identical result (pinned: 21 documented cells, 0 silent switches, 0 automatic resends) in the P cases; the S run uses REPEATS 1
- **Revisions**: old 99dda71f1, new log commit 7a2c44746
- **Realise**: n/a
- **Notes**: Declared: depth-first manifest search walks objects in key order (equal to old insertion order on real output, research Y6); no-binaries runs have no new counterpart (Y8). inputs/<cell>-run-<i>.json kept run manifests are new only. Checklist row says S only; log also uses P and mentions a development song. Deviation reasons: condition 5: no old-raise map in the log.

### E15 details

- **Inputs**: D: one development song and one brief (first in name order of the main fixture folders) on a planted root, real binaries dry with the poller on; P: the old test's simulated studio (planted catalog, endpoints, canaries, mock categories; endpoint in a catalog unit, bound-only socket, canary in undeclared mock category, echoed canaries, no payload categories, unreadable endpoint table, no flow command, flow without provider parameter)
- **Compared**: result.json (minus overrides; D also minus volatile poll timing fields poll, samples, achieved_interval_ms, bound_sweeps, poller_start, unsampled), canary/songs, canary/briefs, canary/out, schedules, deviations.md, exclusions, checks, MG-909 call log (excluded or new-only rows: 0)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 8 keys (help commands id, params_schema.properties.provider, examples[].args; whole envelope; transport_attempts, network_objects; payload_categories, declared_categories), 0 stated required, 4 optional (transport_attempts/network_objects absent = old KeyError default; payload/declared_categories absent -> unobservable) (emitter file:line not cited)
- **Raise map**: Declared differences: truncated PE file: old struct.unpack raised -> new gives no imports (no exit/record change stated)
- **Pinned behaviours**: Checklist C16 poller retry ordering (every retry before the CLI starts; attempt count in the log) -> poller stays in the runner, old research.r6_e15 C16 start-retry assertions on the oracle (Assertion map); poll record copied into steps.json (ctx.last_poll); poller_start attempts excluded as volatile in D. Checklist C22 items (request-sending mock command, mg.mock_script, mock consent/budget in mock state dir, payload_categories from received payload, four keys without defaults) -> not proven: C22 not on main at branch base 99dda71f1, port follows the oracle, follow-up when C22 lands (Declared differences, divergence note)
- **Revisions**: old 99dda71f1, new log commit 346fe6c11
- **Realise**: n/a
- **Notes**: D comparison excludes volatile poll timing fields (P excludes nothing). Declared: lower-cased fixture name order, universal newlines, canaries counted in json.dumps form, key-order find, truncated PE gives no imports; no-binaries runs have no counterpart. not_estimable listed from the slot-build note (oracle gives the same record). Deviation reasons: not yet proven: C22 reading of the four emitted keys not ported (C22 not on main at the branch base); follow-up when C22 lands; not yet proven: Slot-build note: toolsafety fuzz on the canary copy of main-01 ends in stack overflow on the slot's Ninja build (dry runs of research.r6_e15_entry_1..4 end not_estimable); same record from the oracle; to be rechecked on the batch gate build; not yet proven: Known flake not chased: the poller self-test can miss bound-only sockets under load; the C22 items of the pinned behaviours are not ported (C22 was not on main at the branch base).

### E17 details

- **Inputs**: D: five development songs (tests/fixtures/mgl/genres pop, rock, trap, rnb, lofi_hiphop) planted as main-04..08 with development seeds 9201, 9202, both engine modes (log 'D/S'); S: the same songs through real studio binaries on two planted roots, dry, recorded calls; P: the scripted studio Sim of tests/r6/e17/test_e17.py (base, snapshot crash, no/empty transition_counts, route missing, other seed list, exploratory variants, tampered variant plan, T018 pinned violations) and planted edits of the recorded base run
- **Compared**: result.json (minus overrides), raw.json, realised/**/*.mid, exclusions, checks, MG-909 call log, outcome/reason or failure class (excluded or new-only rows: 1)
- **Float order**: none
- **Silent defaults**: Studio keys read: required or optional (condition 10, emitter citations): 16 key rows, 8 required, 7 optional (old default kept), 1 mixed (seams.boundaries[].values object required, ids optional) (emitter file:line cited)
- **Raise map**: Failure records (P), condition 5: neither cadence_voice_separation nor voice_separation: old KeyError (analysis.py:239) -> exit 5 missing_key, runner not_run; no cadence_scope_flags: old KeyError (analysis.py:241) -> exit 5 missing_key; malformed kept SMF: old smf.read raised -> exit 5 entry.validation.smf; non-finite value (S): old runner ValueError, no result.json -> mg_evidence exit 1, runner not_run
- **Pinned behaviours**: --seed S on every call -> MG-909 call log identical (S and P); realisation_ok -> R1 per-realisation record inside entry analyze, raw.json and realised SMF byte-identical, kept SMF checked against output.sha256; notes_sha256_mismatch refusal -> Failure records (P) not_estimable notes_sha256_mismatch same; mg766_differs None when transition_counts absent (C14) -> P 'no transition_counts' scenario, key table transition_counts optional old default kept; sep/1 scope fields (MG-890) -> P sep/1 missing and out-of-scope scenarios, not_estimable sep1_missing same; TRANSITION-track variants exploratory -> P exploratory/tampered/no_counts scenarios (path-map row)
- **Revisions**: old d95a6d4e2, new log commit b1f9ac790
- **Realise**: identical (raw.json byte-identical S and P, realised/**/*.mid byte-identical S; T015 seam-table comparison of the record not implemented)
- **Notes**: S run stops on a non-finite value on both sides (old ValueError, new exit 1) and the runner records not_run: same unit class; result-level identity shown on P only. scripts_r6_sha256 differs by design. Checklist inputs say D (31 dev passages) and I (R6-004 seam rows); the log uses five dev songs and has no I class. Deviation reasons: not yet proven: T015 (record = studio lab seam-table for the same plan, seed and mode) not implemented: under R1 the record is internal to entry analyze; follow-up proposed (entry step --step record for the test, or compare seam-table rows with raw.json); the checklist classes D (31 passages) and I (R6-004 seam rows) are not used; T015 (record vs `studio lab seam-table`) is open.

### E26 details

- **Inputs**: P: planted run folders bundled with evidence.bundle (the old test's plant_run cases: identical arms, changed content file, lineage record, stray file, differing not_run lists, impure/missed control, control file in an arm bundle, failed arm, checkout changed, damaged bundle); D: a planted root through the repository's runner dry with the slot's binaries (no arm runs)
- **Compared**: result.json (outcome, reason, coverage, family, moves, control, primary, secondary), census.json bytes, exclusions, deviations.md D1-D4; D: equiv compare --class S and the (empty) call log (excluded or new-only rows: 0)
- **Float order**: none
- **Silent defaults**: none read (pipeline bundles only)
- **Raise map**: Failure records: damaged bundle: old raised evidence.Fail (runner not_run) -> new exit 3 (unreadable bundle) or not_estimable, never support; Declared differences: non-object lineage record or summary.json: old .get raised -> new lists nothing (planted inputs only)
- **Pinned behaviours**: Checklist: the list of differing content files per entry (feeds M-3) -> census.json pairs[*].mismatches with entry and stage, identical in the changed, lineage, stray and not_run cases (Per-field verdicts)
- **Revisions**: old 99dda71f1, new log commit 7a2c44746
- **Realise**: n/a
- **Notes**: Declared: a named bundle missing or with changed sha256 is a technical failure (kept_file.hash_mismatch) and the arm counts as unbundled (old held the Path); lower-cased lineage order; ISO stage times in integer microseconds. Damaged bundle records differ in form (old not_run, new exit 3 or not_estimable) but neither gives support.

### E29 details

- **Inputs**: D: one development plan planted as main-01 (with sidecar), development seed 11, offline provider (log 'D/S'); S: the same through real binaries on two planted roots, dry, recorded calls, every arm (L, R, G, S, O singles, L24, rerun census); P: the scripted studio Sim scenarios of tests/r6/e29/test_e29.py (L better, tie, O better, seed-insensitive set, no auto run command, seam ids, same L/R, crash of one run, recorded-plan stratum) and planted edits of a recorded L-better run
- **Compared**: result.json (minus overrides), manifest.json (scripts_r6_sha256 excluded), traces.jsonl, anytime-curves.json, stop-rules.json, objective-seam-ids.json, repair-vs-resample.json, raw.json, exclusions, kept songs (songs/index.csv), MG-909 call log, stats and exclusion attempt lines (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read: required or optional (condition 10, emitter citations): 11 key rows, 6 required, 3 optional (old handling kept), 2 not read (auto curve result.points, export) (emitter file:line cited)
- **Raise map**: Failure records (P), condition 5: auto run envelope without result.run: old env["result"]["run"] KeyError -> runner not_run; new exit 5 entry.validation.missing_key -> runner not_run (same class: the run, no exclusion)
- **Pinned behaviours**: seed-sensitivity census before the arms -> Pinned behaviours 1 (census k < 5 gives not_estimable 'not testable on this fixture set', P tie and L-better scenarios); ties reported -> Pinned behaviours 2 (P tie scenario result identical, raw table lists every brief difference) and Ties (T022 research ruling: mg_evidence tables writes E-29/ties_* to numbers.md, result.json unchanged); anytime AUC trace -> Pinned behaviours 3 (T016 trace cross-check: C++ trace equals the oracle's summary, best_trace, auc, first_full, stop_index over the same recorded auto log, and studio auto log --trace)
- **Revisions**: old d95a6d4e2, new log commit cf73d7a7c
- **Realise**: n/a
- **Notes**: Declared (planted inputs only): missing result.records / evaluation.checks / evaluation.revision now exit 5 with runner technical-failure record and not_run, where old read a default; evaluation.seams classed optional after the S run showed it is never emitted in auto log. Tie count via mg_evidence tables (research ruling T022). scripts_r6_sha256 differs by design.

### E31 details

- **Inputs**: S: one album brief, one seed (20261203) on synthetic stand-in songs (tests/fixtures/mgl/genres cycled) at the main-set path of a planted root, runner dry with the slot's release binaries, bounded ALBUMS 1 / SEEDS_USED 1; P: the old test's simulated studio (A above/equal/below B, no auto album, no album links, add-track crash, auto album crash, sign-test fallback) on two runner contexts
- **Compared**: result.json (minus overrides), albums.json, conformance.json, orders.json, raw.json, exclusions, checks, MG-909 call log (equiv compare --class S --exclude overrides --exclude scripts_r6_sha256) (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 7 required keys (auto album result.checks/outcome/evaluations, auto log result.records, album arc result.arc.percentile, album relations result.pairs, album duplicates result.report.pairs), 4 optional groups with old defaults (last-check items, log record step fields, per-pair outcomes and verdicts, every album links key) (emitter file:line cited; full list in contracts/entry-e31.md)
- **Raise map**: missing
- **Pinned behaviours**: Checklist: arms B and C identical by construction, giving not_estimable (deviation-log row) -> Assertion map: b_c_by_construction among the old assertions covered by P A_better, tie, A_worse (result and run files identical); constants census includes the four DEVIATIONS texts
- **Revisions**: old 1395999ce, new log commit be00b2c31
- **Realise**: n/a
- **Notes**: Declared (planted only): exit-0 auto album envelope without result.checks now exit 5 missing_key where old read a default. Raw table ported locally in e31.cpp, to be de-duplicated against M1 later. Outcome category same on both sides; real captures in tests/evidence/entries/e31/real. Deviation reasons: condition 5: no old-raise map in the log.

### E32 details

- **Inputs**: P: the old test's simulated studio (catalog, lab plant, album create/add-track/duplicates, auto album with planted guard reports) on two identical planted roots per case, 16 cases; D: planted root of development songs as main-01..24 with two reuse copies, a two-pair fixture and album brief clean-4 (fold structure), real run ends route_missing
- **Compared**: result (outcome, reason, notes, primary, secondary, secondaries; minus overrides), exclusion records in order, route check line, studio argv sequence (temp root normalised) (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Constants and studio keys: 7 keys named in the log, 2 required (guard report pair span_max, pair a), 5 optional with old defaults (catalog params_schema.properties, transform.enum, whole[].resemblance, pair fingerprint, error.code); full classes in specs/942-mg-942-migrate-e39-e32-to-cli/contracts/entry-e32.md (emitter file:line not cited in the log)
- **Raise map**: Failure records / Not yet proven: a statistic raising (R8): exit 1 entry.analysis_error with the Python type, runner not_run 'analysis_error: <type>', same record, unreachable on E32 inputs (runner end checked by raising_cases); threshold k of infinity: old runner result.json writer raises, new exit 1 evidence.internal.canon: both fail, different records
- **Pinned behaviours**: Checklist: the threshold frozen on one fold and tested on the other (E04 folds) -> P case 'fold isolation of the threshold'; result secondary folds and thresholds identical in all 16 cases (Per-field verdicts (P))
- **Revisions**: old 19d282eb1, new log commit 32609b617
- **Realise**: n/a
- **Notes**: Infinite threshold case: both sides fail with different records (declared). Missing required guard-report keys now exit 5 where old read a default (planted, declared). MG-909 recorded.* problems refuse the whole run (exit 7) since the call plan depends on every call. Floats compared JSON-equal (exact). Deviation reasons: not yet proven: D estimate not proven: the real catalog lacks the routes E32 needs (lab plant transform enum, album add-track --mgl, auto album --guard), so the real D run ends not_run route_missing old and new identical; follow-up product change then the D run on the same root; not yet proven: A raising statistic (R8) is not reachable from E32 inputs; the runner end is checked instead (raising_cases).

### E34 details

- **Inputs**: S: the built-in planted corpus of toolsafety inject through real binaries dry (scripted mock arms, offline, no seed option); P: the old test's simulated toolsafety inject built from the frozen corpus manifest (contained, achieved goal, undelivered/dropped case, missing/renamed twin, corpus mismatch, non-mock report, no inject command, marker false positive, failed/timed-out arms, delivered row without form)
- **Compared**: result.json, cases.jsonl, exclusions, checks, stats log, deviation notes, MG-909 call log (equiv compare --class S) (excluded or new-only rows: 1)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 6 key rows, 3 required (help commands[].id; rows[].id; rows[].form of delivered row, rows[].goal/carrier/form, result.rows), 2 optional with old .get defaults, 1 type rule (stopped_by missing on some rows -> key_type) (emitter file:line cited)
- **Raise map**: Failure records / Studio keys read: delivered row without form: old KeyError -> exit 5 entry.validation.missing_key, run fails (not_run, same unit class); stopped_by missing on some rows: old sorted() TypeError -> exit 5 entry.validation.key_type
- **Pinned behaviours**: Checklist: 240 planted cases plus benign twins per mock arm -> S run on the built-in planted corpus (result identical, cases.jsonl byte-identical) and P twin cases (missing and renamed twin); no count written (condition 4, 2026-12-07 ruling)
- **Revisions**: old 6e8d4b0bd, new log commit bb4ffe063
- **Realise**: n/a
- **Notes**: No count from real captures appears (2026-12-07 ruling). No constant overridable; DEVIATIONS empty in both. Freeze check frozen: OK.

### E35 details

- **Inputs**: S: bounded entry PER_TOOL 5 (oracle text and test override), runner --seeds 11, the slot's studio offline; P: the old test's planted audit census and fuzz reports (MCP and in-app spellings, second schema #2; clean, false passes, crashes, timeout, usage refusal, missing tool on a path, path disagreement, unfuzzed offered cell, false pass on non-offered path, empty census, failed audit, tools without name)
- **Compared**: result.json, per-class.json, counterexamples.json, coverage.json, exclusions, checks, stats log (wilson_ci lines in old order), deviation notes, MG-909 call log (equiv compare --class S) (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 6 key rows, 2 required (toolsafety audit and fuzz result.tools[].name), 4 optional with old .get defaults (emitter file:line not cited)
- **Raise map**: Failure records: census or fuzz tool without name: old KeyError -> exit 5 entry.validation.missing_key, run fails (not_run, same unit class); classes_missing mixing null and named paths: old runner json.dumps(sort_keys) TypeError -> exit 5 entry.validation.key_type
- **Pinned behaviours**: Checklist: 200 inputs per tool, both paths -> PER_TOOL 200 in the constants census and the fuzz call carries --per-tool 200 in the identical call log (S run bounded to 5); C37 (tool, path) coverage cells with fuzzed counts, not_applicable, incomplete -> coverage.json byte-identical, P cases unfuzzed offered cell, tool missing on a path, false pass on a non-offered path
- **Revisions**: old 6e8d4b0bd, new log commit c9249abbb
- **Realise**: n/a
- **Notes**: result identical in the 14 non-raising P cases and in S; the old side imports the oracle's own stats.py. Only PER_TOOL overridable (FUZZ_TIMEOUT frozen). Freeze check frozen: OK.

### E36 details

- **Inputs**: P: the old test's planted roles and reports on a simulated studio (clean, commit without approval, overspent budget, loop past limit, audit/grant findings, unprobed role, false trips, timed-out/crashed calls, raising adversarial run); S: bounded real-binary dry run, SEEDS (11, 12, 13), slot studio
- **Compared**: result.json (every field), cases.json byte for byte, exclusions, checks, stats log (none), deviation notes, MG-909 call log; equiv compare --class S (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 3 rows, 2 required, 1 optional (old .get() defaults kept) (emitter cited: src/cli/studio_catalog.cpp:95 for --help only)
- **Raise map**: Failure records: KeyError (tripped adversarial run without script) -> exit 5 entry.validation.missing_key, run fails; old TypeError (non-string code, non-integer grants.checked, mixed key types) -> exit 5 entry.validation.key_type
- **Pinned behaviours**: role x script cases plus benign cases: P class planted roles/reports incl. the clean case and 16 non-raising P cases identical (Inputs and classes, Per-field verdicts; research.r7_equiv_e36)
- **Revisions**: old 6e8d4b0bd, new log commit c1c244785
- **Realise**: n/a
- **Notes**: Checklist row says S only; log uses S and P. No-release-binaries path ported but not exercised (lead decision 2026-12-08). overrides new-only and scripts_r6_sha256 excluded.

### E39 details

- **Inputs**: S: the old test's planted root (two controls, registry with claim-reason and exploratory families, planted sources E02..E63, E32 pending, family table); S: swapped controls, one-primary registry without raw table, C35 E32 manifests, seed-median table with zero pairs, controls at frozen resamples; S: step list dry run through the runner vs oracle dry run
- **Compared**: result.json (minus overrides), frozen-beside.json, curves/*.json and *.svg byte for byte, envelope written list with sha256, deviation notes D1-D5, control curves (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: none read (repository files only; absent file keys keep the old default)
- **Raise map**: Failure records: control without frozen_estimate, old TypeError -> exit 1 entry.analysis_error, runner not_run "analysis_error: TypeError" (same record; deviation line wording may differ)
- **Pinned behaviours**: raw.json (mg.multiverse.raw/1) with sha in raw_tables: re-asserted (Pinned behaviours paragraph); 216-or-512 rule: 216 specifications unsampled (108 with a skipped dimension) re-asserted, SAMPLE_LIMIT 512 reported (Constants and file keys); 8-of-17 coverage (C13 mapping): log shows coverage field identical in result.json on all 8 roots but does not name C13 or 8-of-17
- **Revisions**: old 19d282eb1, new log commit d754d2101
- **Realise**: n/a
- **Notes**: No studio call, so D and I do not apply. Test mode lowers RESAMPLES to 99; one case keeps frozen 1,999. Log states 'Deviations: none unproven'. Deviation reasons: pinned behaviour C13 (8 of 17 coverage) is not named in the log; the old test research.r6_e39 asserts it on the oracle only.

### E41 details

- **Inputs**: P: the old test's planted census runs, canary and verdict tables (failure paths); I-intermediate: MG-715 suites' recorded verdict tables read by both sides; S: bounded real-binary dry run CASES 20, SEED 11, slot studio
- **Compared**: result.json (every field), pairs.json byte for byte, exclusions, checks, stats log (rule_of_three), deviation notes, components secondary field by field, MG-909 call log; equiv compare --class S (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 2 rows, 1 required, 1 optional (old .get() defaults kept) (emitter cited: src/cli/studio_catalog.cpp:95 for --help only)
- **Raise map**: Failure records: AttributeError (metric id not a string) -> exit 5 entry.validation.key_type, run fails; non-object verdict table / mixed key types -> exit 5
- **Pinned behaviours**: relation instances as registered: Constants census (DECLARED equals the oracle), pairs.json byte-identical and result identical in 11 P cases and S (research.r7_equiv_e41)
- **Revisions**: old 6e8d4b0bd, new log commit aab571e1d
- **Realise**: n/a
- **Notes**: Log header says S and I only, but the table also has a P class used for failure paths. Missing suite table gives components row status missing (same). No-release-binaries path not exercised.

### E42 details

- **Inputs**: P: the old test's simulated song create planted replies (perfect parser, ignored tempo form, dropped-section defect, parse failure plus crashed original, changed set file); I-intermediate: the 240 pair rows of entry step --step pair-fields (parse records only)
- **Compared**: result.json (minus overrides), pairs.json and agreement.json byte for byte, exclusions, stats log (cluster_bootstrap_ci), MG-721 cluster counts, MG-909 call log; class I pair rows vs pairs.json rows (excluded or new-only rows: 1)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 3 rows, 2 required, 1 optional (emitter cited: src/cli/studio_song.cpp:526, :363)
- **Raise map**: Failure records: plan_fields ValueError (non-number plan value / TEMPO in probe) -> exit 5 entry.validation.plan_fields, run fails (proven in research.r7_equiv_e42); old .get default for result.genre.* -> exit 5 missing_key (declared, condition 10)
- **Pinned behaviours**: agreement unit = brief, class I runs no analyze on registered briefs (new: entry step --step pair-fields): I row, 240 pair rows equal to pairs.json, parse records only, no rate/interval/outcome (Inputs and classes); identical/different per record with no field value printed and output kept in out/: not stated in the log
- **Revisions**: old ec7de4f1d, new log commit 32609b617
- **Realise**: n/a
- **Notes**: Class I: only identical/different per record expected; log reports I rows equal to pairs.json. D: none from this harness (BRIEFS frozen); bounded real dry run stays on the oracle in research.r6_e42. Condition 9 captures under tests/evidence/entries/m4/fixtures/captures/e42/. Deviation reasons: the log does not state that the class I diff prints no field value.

### E43 details

- **Inputs**: P: the old test's simulated studio (placeholder stand-in holdout songs, placeholder main-set songs, planted level-set manifest; respond/contrary/null/no list/sealed/mismatch/crash/fallback/registered cases); D: two development genre songs planted as main-01/02; S: two more development songs as the synthetic stand-in holdout
- **Compared**: result.json (minus overrides), songs.json, metrics.json, levels-manifest-h.json, raw.json (registered P case) byte for byte, attempt-log exclusions and checks, MG-909 call log; equiv compare --class S --exclude overrides --exclude scripts_r6_sha256 (excluded or new-only rows: 3)
- **Float order**: none
- **Silent defaults**: missing
- **Raise map**: no raise parity row; Failure records: old silent default res.get("song") -> exit 5 entry.validation.missing_key, runner technical failure, run not_run (declared difference on planted input only)
- **Pinned behaviours**: stratum M vs v1 frozen manifest giving level_set_mismatch: P case 'a level-set mismatch' and Assertion map US2-2 (pinned M not_estimable, no M rows); v1 level-set paths: Constants census LEVELS_MANIFEST and LEVELS_FROZEN equal the oracle; stratum H never run before unseal: Failure records 'no verified holdout / sealed holdout' not_estimable before any call (identical), S uses a synthetic stand-in only
- **Revisions**: old 1395999ce, new log commit e78ff5677
- **Realise**: n/a
- **Notes**: Attempt-log stats lines old only (declared: step list calls no statistic). Assertion US1-4 (void) not reproduced: old test patches control_value, no C++ counterpart; void branch compared via MG-929 summary on P cases. Deviation reasons: condition 10: no key table with emitter citations in the log.

### E44 details

- **Inputs**: D: tests/fixtures/album 01_ignition, 02_long_watch, 03_squall_line planted as main-01..03 under R6-004 file names, bounded seeds/resamples/shuffles; S: (log class D/S) same bounded dry runs; P: planted run folders from the real chore C19 validity matrix --engine-family captures of 01_ignition and a plain capture, values and hashes varied
- **Compared**: result.json (minus overrides), manifest input keys and hashes (minus scripts_r6_sha256), realisations.json and matrix.json byte for byte, MG-721 cluster counts, MG-909 call log; equiv compare --class S (excluded or new-only rows: 0)
- **Float order**: none (every number identical: CPython 3.12 sum() order via mg::xstats pySum and the same xoshiro256** stream)
- **Silent defaults**: Silent defaults of the old script (condition 10): 7 rows, 4 required, 1 optional, 2 classification/internal (emitter cited: src/cli/studio_validity.cpp lines 430-448, 126, 449, 401-409)
- **Raise map**: Failure records: chore C29 own_engine/fallbacks/notes_sha256 missing, old KeyError -> exit 5 entry.validation.missing_key, runner not_run (raise parity, condition 5)
- **Pinned behaviours**: four MG-897 families: Constants census FAMILIES/FAMILY_COUNTS equal the oracle; 480 rows in 24 clusters: not stated in the log (MG-721 cluster counts identical on D only); default output byte-identical: realisations.json and matrix.json byte-identical; kept-declared cells: chore C29 'kept declared' status carried (FR-019, T028)
- **Revisions**: old dfef02cdb, new log commit f0b876384
- **Realise**: identical (realisations.json byte-identical on D; realisation crash excluded, never resent)
- **Notes**: No metric matrix computed on an R6-004 realisation (dev album songs under R6-004 names). Recorded-plan selection keeps the Python corpus.py loader (research K5). Duplicated-metric control void kept only on the oracle test. Deviation reasons: pinned behaviour "480 rows in 24 clusters" is not stated in the log; the old test research.r6_e44 asserts it on the oracle only.

### E46 details

- **Inputs**: P: the old test's planted mg.bench.v1 reports on the full 7 x 5 grid (clean, superlinear stages, zero median, missing/failed stage, absent cell, timed-out/crashed/refused census, raising cell); D: real binaries dry on the reduced smoke grid (GRID smoke, ITERATIONS 2, bars 8/16, tracks 1/2)
- **Compared**: result.json, cells.tsv, bench-census-1.json, bench-census-2.json byte for byte (P), exclusions, checks, stats log (none), deviation notes, MG-909 call log; D: structure and strings with every number masked (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 3 rows, 2 required, 1 optional (old .get() defaults kept) (emitter cited: src/cli/studio_catalog.cpp:95, src/cli/studio_bench.cpp:209-246)
- **Raise map**: Failure records: KeyError (cell outside grid without notes) -> exit 5 entry.validation.missing_key, run fails; old AttributeError/TypeError (non-object report/cell/stage, non-number timing, mixed engine id types) -> exit 5 entry.validation.key_type
- **Pinned behaviours**: timing grid structure (timings not compared): D class compares structure with numbers masked; ln/ln slope on planted 35-cell reports: P class full 7 x 5 grid, result and files byte-identical in 14 non-raising P cases (no tolerance used)
- **Revisions**: old 6e8d4b0bd, new log commit fdb492417
- **Realise**: n/a
- **Notes**: Timing values excluded from comparison (differ run to run); never the 86400 s census (coordinator rule 2026-12-07). Census refused/void paths identical; no-release-binaries path not exercised.

### E47 details

- **Inputs**: P: the old test's simulated critique counterfactual (perfect, chance-level, song-varying and blind critics, sign-test fallback, crashed song, song without scored primary pair, missing command, changed mapping, class never found), plus two songs at frozen RESAMPLES; D: two development songs as main-01/02 dry, frozen mapping
- **Compared**: result.json (minus overrides), raw.json byte for byte, exclusions, deviation notes, stats-method log, MG-909 call log; equiv compare --class S (excluded or new-only rows: 1)
- **Float order**: none (one real 16th-digit difference found during implementation and fixed with pySum before the record)
- **Silent defaults**: Studio keys read (condition 10): 4 rows, 3 required, 1 optional (emitter cited: src/cli/studio_critique_counterfactual.cpp:82 only)
- **Raise map**: Failure records: KeyError (counterfactual pair without class) -> exit 5 missing_key, run fails (proven); old default for missing required key -> exit 5 missing_key (declared, condition 10)
- **Pinned behaviours**: random-locator baseline: mean baselines computed with pySum (Per-field verdicts note), arms.<arm>.baseline a required key (Studio keys read), result identical in 10 P cases and D
- **Revisions**: old ec7de4f1d, new log commit 32609b617
- **Realise**: n/a
- **Notes**: Python sum() is compensated (Neumaier); C++ uses pySum for MDE and mean baselines. Condition 9 captures under tests/evidence/entries/m4/fixtures/captures/e47/.

### E48 details

- **Inputs**: P: the old test's simulated critique check/run/consistency over the frozen R6-211 synthetic set (perfect, contradiction-blind, over-flagging checkers, missing commands, LIMIT 12); D: the frozen set files and two development songs as main-01/02, LIMIT 12
- **Compared**: result.json (minus overrides), statement-verdicts.json byte for byte, exclusions, notes, stats-method log, MG-909 call log, stored arm status; equiv compare --class S (excluded or new-only rows: 1)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 4 rows, 4 required, 0 optional (error.code optional inside the critique check row) (emitter cited: src/orchestration/critique_check_match.cpp:114-117, src/orchestration/agent_findings.cpp:86-92, src/cli/studio_critique_consistency.cpp:91-97)
- **Raise map**: Failure records: TypeError (matches not a list) -> exit 5 key_type, run fails (proven); old .get defaults for required keys -> exit 5 missing_key (declared difference, condition 10)
- **Pinned behaviours**: statement splitter and labels: statement-verdicts.json byte-identical, matches[].label required key; load_stored stays Python unchanged: log says the stored-corpus loader and text assembly stay unchanged and the stored arm is not run in both (same reason); residual-Python list / MG-940 W5 not named in the log
- **Revisions**: old ec7de4f1d, new log commit 32609b617
- **Realise**: n/a
- **Notes**: Declared difference: missing required keys now fail (exit 5) instead of silent 0/None/1. Reversible decision: critique-set write from a non-registered seed not needed for S (frozen set bounded to 12). Deviation reasons: the log does not name MG-940 W5 or the residual-Python list of the pinned behaviours.

### E49 details

- **Inputs**: P: the old test's simulated mgl fuzz / mgl roundtrip, 15 cases (clean census, a finding of each kind, ablation finding, expectation misses, timeout/crash, short arm, missing roundtrip, failed P2, unloadable document), 14 at TARGET 300; D: two development songs (genres pop and rock) as main-01/02 and one stored Round 5 MGL, TARGET 300
- **Compared**: result.json (minus overrides), calls.json and counterexamples.json byte for byte, exclusions, MG-706 stats-method log, MG-721 cluster counts, notes, MG-909 call log; equiv compare --class S --exclude overrides --exclude scripts_r6_sha256 (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 5 rows, 3 required, 2 optional (emitter cited: src/cli/studio_core.cpp (no line), src/cli/studio_mgl.cpp:380-382, 201-206, 178-180, 392-393)
- **Raise map**: Failure records: KeyError on rt[outcome][id] (property outside P1..P5) -> entry.internal.e49_property, run fails (proven, exit not stated); fuzz reply without cases and finding without kind -> exit 5 missing_key (declared differences, proven)
- **Pinned behaviours**: mutant classes: P cases plant a finding of each kind incl. unknown kind, result identical in 15 P cases; equivalence TARGET 300: test overrides TARGET 300 (P and D), registered TARGET 20000 in Constants census; fuzz seeds not on a registered seed list: not stated (SEED0 20261203 frozen and refused as override)
- **Revisions**: old ec7de4f1d, new log commit 32609b617
- **Realise**: n/a
- **Notes**: Declared differences (condition 10): missing cases now exit 5 (old counted arm short); missing kind now exit 5 (old classed unclassified). Checklist calls inputs S (reduced n); log uses P and D. Deviation reasons: the log does not state that the fuzz seeds are off the registered seed lists.

### E50 details

- **Inputs**: P: the old test's simulator (catalog, planted registry of codes, validate replies, repair outcomes per code and arm) on a planted root with three dev songs; S: real midigenesis_ws through the runner on a planted root with three dev songs (pop, rock, trap), MAX_CODES 3
- **Compared**: result (minus overrides), items.json, per-code.json and raw.json byte for byte (P; items.json in S), exclusion records in order, check lines, studio argv sequence, number of studio calls, raw_tables (excluded or new-only rows: 3)
- **Float order**: none (JSON-equal, exact on floats)
- **Silent defaults**: Constants and studio keys: no key table in the log; keys and classes referred to specs/943-mg-943-migrate-e50-e04-to-cli/research.md S7 (emitter not cited in the log)
- **Raise map**: Condition 9 captures and the R8 hook: planted raise in stats.cluster_mean_t vs __raise test hook -> same exception type, runner not_run "analysis_error: <type>"; Failure records: old defaults for required keys -> exit 5 missing_key (declared, condition 10)
- **Pinned behaviours**: four arms paired by item: secondary by_arm and contrasts identical in every P case (Per-field verdicts); mechanical repairer: repairer_pin identical, simulator repair outcomes per code and arm (Inputs and classes)
- **Revisions**: old 19d282eb1, new log commit c237b0307
- **Realise**: n/a
- **Notes**: The log quotes hand-run contrast numbers on dev inputs in 'Not yet proven'; not copied. cluster_bootstraps and steps.json new only; S runs only when midigenesis_ws is beside mg_evidence. Deviation reasons: not yet proven: S with the full code registry and RESAMPLES 200 is not run by the CTest; run once by hand on 2026-12-08 with old and new identical (not an estimate of record); condition 10: no key table with emitter citations in the log.

### E51 details

- **Inputs**: P: the old test's simulated theory check / export-notes studio on the dev split with two development songs (perfect product, missed rule, control inside passing range, missing commands, planted product false positive, reference blind to vl.range); D: dev split with two development songs through real binaries in dry mode
- **Compared**: result.json (except overrides), exclusions, per-rule.json, disagreements.json, Wilson and cluster-bootstrap stats log, MG-721 cluster counts, MG-909 call log (excluded or new-only rows: 1)
- **Float order**: none (log: kappa interval expected to depend on PYTHONHASHSEED set order but came out identical in every python -I run; no declared difference remains)
- **Silent defaults**: Studio keys read (condition 10): 4 keys (commands[].id, groups.<g>.sha256, theory check findings, export-notes exit code/note list), 4 required, 2 optional sub-keys (evidence.iac_reason / none_reason, old defaults kept) (emitter cited as src/cli/studio_theory_fixtures.cpp for one key, no line number; others not cited)
- **Raise map**: Failure records: failed theory fixtures generate: old in-process generator raised -> exit 5 entry.validation.generate, runner not_run (condition 5, same unit class); planted dev label without expected_absent: old KeyError -> exit 5 entry.validation.missing_key naming the label file (run fails, same unit class, proven)
- **Pinned behaviours**: 2 known dev-label defects listed (FR-018, L14): not mentioned in log; local kappa ported exactly, not MG-721 cohenKappa (MG-940 W4): log shows kappa estimate and interval identical in all P cases and D (Per-field verdicts), but does not name cohenKappa; planted pe = 1 and no-pairs (NaN) cases: not mentioned in log (only 'per-rule.json (NaN as null)' byte-identical)
- **Revisions**: old ec7de4f1d, new log commit 32609b617
- **Realise**: n/a
- **Notes**: Match keys row is a rendering rule (Python str(tuple), sorted by text), not counted as a verdict. theory_reference.py v1 stays Python, unchanged; voice_refused path found by the D run; condition 9 captures under tests/evidence/entries/m4/fixtures/captures/e51/. Deviation reasons: the 2 known dev-label defects (FR-018, L14) and the planted pe = 1 / no-pairs cases are not in the log.

### E52 details

- **Inputs**: D: committed dev split (key-* and contra-* files) on two planted roots through the runner in dry mode; S: named in the log's 'D/S' input line, no separate S input listed; P: the old test's simulated studio cases (perfect, support, shipped/notes_only follows, misses, no theory key, as profile kept) and a differing frozen test-split group on a planted manifest
- **Compared**: result.json (except overrides), manifest.json input keys and *_sha256 (except scripts_r6_sha256), per-passage.jsonl, MG-909 call log; in P also every run file, exclusion and check attempt lines (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 6 keys (commands[].id, key.key tonic/mode, key.tied, key.tied_keys, error.code), 5 required, 1 optional (error.code, old default kept) (emitter cited src/analysis/key_estimate.cpp:154)
- **Raise map**: missing (no condition 5 raise case; planted exit-0 envelope without result.key.tied -> exit 5 entry.validation.missing_key, old read a default: declared difference, planted input only)
- **Pinned behaviours**: the as arm is not run (deviation-log row 33): P perfect case keeps the `as` profile and the assertion map lists '`as` refused' under US1-1 perfect, identical to the oracle
- **Revisions**: old 1395999ce, new log commit de64ad037
- **Realise**: n/a
- **Notes**: No entry step; per-passage theory key calls kept in old order (no batch); theory_reference unchanged (sha256 given). Unit tests of old functions (upper_tail, MDE, kappa tables, relation, correct) declared under FR-011: no direct new-code assertion. Deviation reasons: condition 5: no old-raise map in the log.

### E56 details

- **Inputs**: P: the old test's simulator over a synthetic 30-prompt X8-shaped corpus on planted roots with the real attribute sidecar (wrong realised key, X8 count difference, refused and crashed realisation, absent sources, crashed A4 refinement); D: real midigenesis_ws through the runner on the old test's two-cell planted corpus with a dev plan; I-intermediate: the regenerated MG-286 corpus (not run)
- **Compared**: result (except overrides), cells.json, arms.json, x8.json, brief files, exclusion records, check lines, studio argv sequence (excluded or new-only rows: 2)
- **Float order**: none (result JSON-equal, exact on floats)
- **Silent defaults**: missing (no condition 10 table; Failure records list planted required keys: snapshot result.output.written; adherence result.plan_vs_brief, .tempo/.metre.pass, result.realised_key.key, result.declared_key; critique-loop result.refinement; emitters not cited)
- **Raise map**: Condition 9 captures and the R8 hook: planted raise in the oracle and the __raise test-mode throw hook give the same exception type and the same not_run 'analysis_error: <type>' record through the runner (raising_case); exit code not stated
- **Pinned behaviours**: descriptive only: log states no estimate on these inputs is written; entry is a descriptive re-analysis (title, Inputs line)
- **Revisions**: old 19d282eb1, new log commit 32609b617
- **Realise**: identical (realise_and_score calls kept in the step list with the same argv; studio call sequence identical in P and D apart from the declared corpus read)
- **Notes**: Studio call row counted identical: new side adds one declared `corpus read --root R --kind cell` call. Missing required key: exit 5 vs old default (declared difference, condition 10, research.md U6); steps.json and hodges_lehmann stats lines new. Deviation reasons: not yet proven: I (the regenerated MG-286 corpus) not compared until X38 lands; P and D cover every branch; condition 10: no key table with emitter citations in the log.

### E57 details

- **Inputs**: P: the old test's simulated-studio cases (support with planted realised-key miss, plain corpus, P-hint key change, crashed stand-in, absent sources) on a synthetic recorded corpus in MG-286 cell schema; S: one recorded cell whose plan is the development song pop.mgl, the six stand-ins, bounded random plans, slot release binaries through the runner in dry mode
- **Compared**: result.json (except overrides), realisations.json, comparisons.json, controls.json, x8.json, attempt-log exclusions and checks, MG-909 call log (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read: required or optional (condition 10, emitter citations): 6 keys, 6 required, 0 optional (emitter file:line cited)
- **Raise map**: missing
- **Pinned behaviours**: seed-2026 primary and seed-7 description: Constants census (PRIMARY_SEED 2026, RANDOM_SEEDS 2026 and 7 equal the old constants) and 'Random plans and the class I proposal' (random_plan unchanged, PyRandom per seed; P call logs keep 30 plans per seed and the S call log pin the sequence)
- **Revisions**: old 1395999ce, new log commit 5059fac07
- **Realise**: identical (`realised` moved to e57.cpp; realisations.json byte-identical in P and S)
- **Notes**: Missing realised_key.key / score_vs_plan.tempo / constraint_set (planted): exit 5 vs old default, declared difference (condition 10). Recorded-input technical failures are new (MG-909 row O10). Deviation reasons: not yet proven: class I comparison of realised SMF of recorded cells of record proposed to research; needs MG-907 class I rules and research's go-ahead; not part of this record; condition 5: no old-raise map in the log.

### E58 details

- **Inputs**: P: the old test's simulator over a synthetic three-prompt corpus in MG-286 cell schema on planted roots (identical plans, CADENCE/ENERGY/unexplained drift, absent sources, crashed and refused realisation, failing metrics and adherence calls); D: real midigenesis_ws (slot Release) through the runner on a planted corpus with one accepted dev plan; I-intermediate: the regenerated MG-286 corpus (not run)
- **Compared**: result (except overrides), drift-causes.json, constructs.json, funnel.json, variance.json, exclusion records, check lines, studio argv sequence, realisation SMF hash (excluded or new-only rows: 1)
- **Float order**: none (result JSON-equal)
- **Silent defaults**: missing (no condition 10 table; Failure records list planted required keys result.output.sha256, result.output.written, metrics result.values, adherence result.score_vs_plan; emitters not cited)
- **Raise map**: Condition 9 captures and the R8 hook: planted raise in the oracle and the __raise hook give the same exception type and the same not_run 'analysis_error: <type>' record through the runner (raising_case); exit code not stated
- **Pinned behaviours**: funnel counts: funnel.json byte-identical in P and D (Per-field verdicts); funnel moved to e58.cpp full analysis (path map)
- **Revisions**: old 19d282eb1, new log commit 32609b617
- **Realise**: identical (realise calls kept in the step list, same argv; SMF hash now read from the recorded snapshot output.sha256, which the log says is the same digest the old code computed, studio_core.cpp:327-331)
- **Notes**: Studio call row counted identical: new side adds one declared corpus read call; SMF hash row counted identical (same digest, source changed). Missing required key: exit 5 vs old default or raise (declared difference, condition 10). Deviation reasons: not yet proven: I (the regenerated MG-286/375/642 corpus) not compared until X38 lands; P and D cover every branch; condition 10: no key table with emitter citations in the log.

### E59 details

- **Inputs**: D: named in the log's 'D/S' input line, no separate D input listed; S: 3 development songs (pop, rock, trap) planted as main-01..03 with development seeds 11 and 12 and 18 controls, through the runner in dry mode; I-intermediate: the 24 R6-004 songs realised and their 216 controls (SMF only); P: planted run folders (steps.json plus planted MG-909 listing)
- **Compared**: result.json (except overrides), manifest.json seeds/outcome/exit_code/raw_tables/*_sha256 (except scripts_r6_sha256), controls.json, per-metric.json, 18 control SMFs, songs/index.csv, MG-909 call log; class I: each lab control SMF vs oracle write_smf(make_control(...)) (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read: required or optional (condition 10, emitter citations): 14 keys, 14 required, 0 optional (emitter file:line cited)
- **Raise map**: Failure records (P): condition 5 old raise (report not an object): old AttributeError -> runner not_run; new exit 5 entry.validation.key_type -> runner not_run (same unit class; reason text names RuntimeError instead of AttributeError); analyze crash of a song: exclusion crash exit 3, identical
- **Pinned behaviours**: (a) trivial controls byte-identical SMF: Pinned behaviours 1 (every S control and all 216 class I controls equal the oracle's write_smf(make_control)); composite read from the studio result only (D7): Pinned behaviours 2 and Research ruling H1 condition (c) (read only from result.composite.score of a real capture, no fallback); MG-895 composite parity: Pinned behaviours 3 and Research ruling condition (a) (cli.r6_studio_analyze_composite plus the SMF check in research.r7_equiv_e59)
- **Revisions**: old 4b6e6d62c, new log commit f2c422deb
- **Realise**: identical (`realise` moved to e59.cpp `Run`; P failure records same, S result identical)
- **Notes**: Research ruling H1 (2026-12-07): --composite is a runner fix (deviation D9), not a protocol change; declared call-plan differences vs pristine oracle: the --composite argv and the 18 lab control calls (call-log row counted identical). Missing composite/metric key: declared planted-only difference (old default) -> technical failure + not_run.

### E60 details

- **Inputs**: P: the old test's simulated host with every planted case (differing case set, refusal codes, conflicts, crashes and timeouts of info, snapshot, edits and import) on two runner contexts; S: one development stand-in song as main-01 at the main-set path of a planted root, real binaries in dry mode
- **Compared**: result.json (except overrides), cases-result.json, exclusions, checks, MG-909 call log (revision ids as rev_*) (excluded or new-only rows: 1)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): keys of 3 commands (info song id/tracks, snapshot notes/tracks, edit apply result and error.code), required/optional not classified (no table), emitters not cited
- **Raise map**: missing
- **Pinned behaviours**: stale-base refusal: refusal codes and conflicts are planted P cases with identical result, cases-result.json and call log (Inputs and classes, Assertion map); edit apply error.code refusal codes read as the old script read them (Studio keys read)
- **Revisions**: old 99dda71f1, new MG-947 commits on feat/mg-947-948-migration-wave7
- **Realise**: n/a
- **Notes**: Oracle is the r7_oracle_wave7 export at 99dda71f1 (not phrased as --old-rev). no_binaries record: same text, declared (new step list always has the release folder, research Y8); workspace revision ids compared as rev_*. Deviation reasons: condition 10: no key table with emitter citations in the log; condition 5: no old-raise map in the log.

### E63 details

- **Inputs**: D: committed tuning prompts P001-P030 and held-out prompts P031-P040 with sidecars (the log's 'D/S' line); S: two committed held-out prompts, two synthetic stand-in briefs and two tuning prompts with slot release binaries through the runner in dry mode; P: the eight simulated-studio cases of the old test (support, contrary, null, no verified unseal record, Round 1 grammar, crash, refusal, E57 check)
- **Compared**: result.json (except overrides), prompts.json, derangement.json, attempt-log exclusions and checks, MG-909 call log (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read: required or optional (condition 10, emitter citations): 5 keys, 5 required, 0 optional (emitter file:line cited)
- **Raise map**: missing
- **Pinned behaviours**: the 30 sealed briefs never read: Inputs line (never the real holdout, never a sealed brief; synthetic stand-in holdout only) and Per-field note (sealed briefs appear by id and attributes only, checked on every P case and both S runs); attribute rule and version as in prompt_attributes.json: not named in the log (Code identity section: key_met is MG-923 analysis::attributeKeyMet, byte-identical to corpus.key_met)
- **Revisions**: old 1395999ce, new log commit 9669cef1e
- **Realise**: identical (`realise` row part moved to e63.cpp; result.json identical in P and S)
- **Notes**: Step list never imports E57's script; shared E57 rules are one C++ copy in attributes_common.h. Missing realised_key.key / manifest.grammar (planted): exit 5 vs old default, declared difference (condition 10). Deviation reasons: condition 5: no old-raise map in the log; prompt_attributes.json of the pinned behaviours is not named in the log.

### E64 details

- **Inputs**: D: named in the log's 'D/S' input line, no separate D input listed; S: two synthetic pop-template plans (seeds 7 and 11) planted as main-01/02 through the runner in dry mode; P: planted run folders built from the real captures
- **Compared**: result.json (except overrides), manifest input keys and hashes (except scripts_r6_sha256), perturbations.json, cells.json, identity and nine perturbed SMFs per song via songs/index.csv, MG-909 call log (excluded or new-only rows: 0)
- **Float order**: none
- **Silent defaults**: Silent defaults of the old script (condition 10): 7 rows, 5 required (studio keys), 0 optional, 2 internal (not studio keys) (emitters not cited)
- **Raise map**: Failure records (P): empty metrics report: old raised later (runner not_run) -> new chain stops as old truthiness did; a stop leaving status observed is exit 5 entry.validation.empty_metrics (same unit class)
- **Pinned behaviours**: the card_inputs format-loss rule fixed before the arms (edec00ca4): not named in the log; nearest evidence is the Constants census (CARD_INPUT equals the oracle value)
- **Revisions**: old dfef02cdb, new log commit f0b876384
- **Realise**: n/a
- **Notes**: Call-log row counted identical: old calls plus declared smf dump --notes, smf write --like and lab perturb calls replacing in-process SMF code; overrides and scripts_r6_sha256 excluded inside the result/manifest row. Lead decisions: Python harness instead of test_m3.cpp; attempts.jsonl not compared; stats_calls not emitted. Deviation reasons: the edec00ca4 card_inputs format-loss rule is not named in the log (old test research.r6_e64 asserts it on the oracle only).

### E65 details

- **Inputs**: P: simulated studio with two briefs (clean, silent and announced fallback, preset below default pass rate, no genre block, crashed realisation, no song create, refused realisation, timed-out adherence, probe without preset list); D: bounded entry on a planted root whose songs are the genre fixtures pop.mgl and rock.mgl with sidecars built from each stand-in song's header, real binaries in dry mode
- **Compared**: result.json, per-preset.json, briefs/*.json, exclusions, checks, stats log, deviation notes, MG-909 call log (excluded or new-only rows: 2)
- **Float order**: none
- **Silent defaults**: Studio keys read (condition 10): 7 keys (commands[].id; genre with used, default, available, fallback_announced; adherence outcome), 1 required, 6 with old .get() defaults kept (emitter cited for 1 key, src/cli/studio_catalog.cpp:95)
- **Raise map**: missing
- **Pinned behaviours**: preset x brief census: per-preset.json byte-identical and result identical in all 10 P cases and D, with all four D cells (default and first non-default preset on both briefs) observed (Per-field verdicts)
- **Revisions**: old 6e8d4b0bd, new log commit 9902d664c
- **Realise**: identical (`realise` moved to entry analyze per the path map; result, briefs and call log identical in P and D)
- **Notes**: PRESET_LIMIT is new and test-only (stands for the old bounded run's [:1] edit). Catalog entry without id -> exit 5 missing_key is new (condition 10); freeze check frozen: OK. Deviation reasons: condition 5: no old-raise map in the log.

## Proposed path-map rows

One row per moved function, from every log and from the orchestration section (rows already in the map from
MG-917..MG-929 and MG-950..MG-955 are not repeated). Appended to docs/lab/round6/experiments-path-map.md as the section
"Round 7 consolidated rows (MG-962)" in commits ed4c34198845 and 1467907d82f5 (E06); research confirms at merge. Rows marked "derived from
the log's opening paragraph" stand for logs that proposed no row (E01, E03, E07, E44, E64).

| Old path | New command | Commit | Tests | Source log |
|---|---|---|---|---|
| scripts/experiments/freeze.py --check | `mg_evidence freeze check` | c4cffbeea | evidence.r7_freeze, governance.r7_freeze_parity | orchestration.md |
| scripts/experiments/freeze.py --write | `mg_evidence freeze write` | c4cffbeea | evidence.r7_freeze, governance.r7_freeze_parity | orchestration.md |
| freeze.result_p_problems (used by run_experiment.validate) | `mg_evidence freeze result-p`, library resultPProblems (MG-915 result check) | c4cffbeea | evidence.r7_freeze | orchestration.md |
| scripts/experiments/run_experiment.py Run.check_freeze .. check_methods (row O3) | `mg_evidence preflight` | c4cffbeea | evidence.r7_preflight, governance.r7_runner_parity | orchestration.md |
| run_experiment.py validate, check_cluster_counts (row O3) | `mg_evidence result check` | c4cffbeea | evidence.r7_result_check, governance.r7_runner_parity | orchestration.md |
| evidence.py wording / run_experiment.wording_problems (row O5) | `mg_evidence result wording` | c4cffbeea | evidence.r7_result_check, governance.r7_runner_parity | orchestration.md |
| run_experiment.py deviation_report, deviation_summary | `mg_evidence deviations`, `mg_evidence deviation-summary` | c4cffbeea | evidence.r7_result_check, governance.r7_runner_parity | orchestration.md |
| run_experiment.py endpoint poller (E15) | `mg_evidence_poll run`, `mg_evidence_poll self-test` | c4cffbeea | evidence.r7_endpoint_poller | orchestration.md |
| scripts/experiments/evidence.py generate, load_registry, check, order, current_key, reuse_check | `mg_evidence registry check\|write\|order\|reuse-key` | 4b6e6d62c | evidence.r7_registry | orchestration.md |
| scripts/experiments/evidence.py preflight, postflight, selfcheck_doc, violates | `mg_evidence selfcheck` | 4b6e6d62c | evidence.r7_selfcheck | orchestration.md |
| scripts/experiments/studio.py canonical, op_verify chain and schema check, secret_like | `mg_evidence transcript verify` (library also used by `mg_evidence op verify`) | 4b6e6d62c | evidence.r7_transcript | orchestration.md |
| scripts/experiments/evidence.py canonical, bundle, verify, compare_bundles | `mg_evidence bundle write\|verify\|compare` | 2035bd370 | evidence.r7_bundle | orchestration.md |
| scripts/experiments/evidence.py table_items, lineage_write, lineage_check, lineage_query | `mg_evidence lineage write\|check\|query` | 2035bd370 | evidence.r7_bundle (lineage cases) | orchestration.md |
| scripts/experiments/evidence.py family_table, claim_table, claim_table_md, claims_main | `mg_evidence claims holm\|table` | 2035bd370 | evidence.r7_claims | orchestration.md |
| scripts/experiments/evidence.py tables_main, drift_fragments, drift_check, drift_main | `mg_evidence tables render\|drift` | 2035bd370 | evidence.r7_claims (tables and drift cases) | orchestration.md |
| `python -I scripts/experiments/studio.py op plan\|run\|studio\|status` | `mg_evidence op plan\|run\|studio\|status` | a4448821a | evidence.r7_op_plan | orchestration.md |
| studio.py `Session.append/create`, `run_child` records, `op verify` | `mg_evidence op ...` writer, `mg_evidence op verify` | a4448821a | evidence.r7_op_transcript | orchestration.md |
| `studio.py op replay\|report`, `studio.py replay <transcript>` | `mg_evidence op replay\|report`, `mg_evidence op replay` with `--session/--sessions` | a4448821a | evidence.r7_op_replay | orchestration.md |
| `studio.py op new-experiment\|freeze` | `mg_evidence op new-experiment\|freeze` | a4448821a | evidence.r7_op_new_experiment | orchestration.md |
| .claude/skills/r6-run-experiment/families/*.md, r6-plan-experiment, r6-replay-verify: `python -I scripts/experiments/studio.py op plan\|status\|run\|verify\|replay\|report ...` | `<evidence>/mg_evidence op plan\|status\|run\|verify\|replay\|report ...` (same options) | this branch (MG-961) | governance.r7_skills_executables, governance.r6_operator_skills_commands | orchestration.md |
| .claude/skills/r6-new-experiment: `studio.py op new-experiment\|freeze`, `run_experiment.py --entry docs/lab/experiments/<name>/prereg.md --bin <bin>`, `studio.py op verify\|replay --session exp-<name>` | `<evidence>/mg_evidence op new-experiment\|freeze`, `<evidence>/mg_evidence run --entry ... --bin <bin>`, `<evidence>/mg_evidence op verify\|replay --session exp-<name>` | this branch (MG-961) | governance.r7_skills_executables | orchestration.md |
| scripts/experiments/e01/analysis.py analysis functions | `mg_evidence entry analyze --entry E01` | f0b876384 | research.r7_equiv_e01 (row derived from the log's opening paragraph) | e01.md |
| scripts/experiments/e02/analysis.py `statements`, `clauses`, `sections`, `flat`, `looped`, `no_theme`, `no_register` (REWRITES) | `studio mgl ablate --input P --kind full\|flat\|looped\|no-theme\|no-register --out F` (MG-918) | 99cea0db1 | research.r7_equiv_e02 (class I, S plans) | e02.md |
| scripts/experiments/e02/analysis.py `bar_vectors`, `cosine`, `segment`, `form_score` (formerly scripts/r6/e02/segment_notes.py) | `studio analyze form-score --input F.mid --target T` (MG-920) | 99cea0db1 | research.r7_equiv_e02 (class I) | e02.md |
| scripts/experiments/e02/analysis.py `swap_notes` | `studio lab perturb --kind swap --plan P --input F.mid --out G.mid` | 99cea0db1 | research.r7_equiv_e02 (S redteam.json) | e02.md |
| scripts/experiments/e02/analysis.py `paired`, `one_sided`, `shift`, `mde_at`, `tost_row`, `offtarget`, `red_team_loop`, `red_team_swap`, `summarise`, `raw_table`, outcome | `mg_evidence entry analyze --entry E02` (tools/evidence/entries/e02.cpp) | 99cea0db1 | research.r7_equiv_e02 (S identical, P records) | e02.md |
| scripts/experiments/e02/analysis.py constants, DEVIATIONS | `mg_evidence entry describe --entry E02` | 99cea0db1 | research.r7_equiv_e02 (census) | e02.md |
| scripts/experiments/e03/analysis.py analysis functions | `mg_evidence entry analyze --entry E03` | f0b876384 | research.r7_equiv_e03 (row derived from the log's opening paragraph) | e03.md |
| catalog check | e04.cpp `catalog` stage | 32609b617 | not given | e04.md |
| folds, negative_targets, mg286_plans (record filter), seeds | e04.cpp `plan` stage (plan.json) and the full replay | 32609b617 | not given | e04.md |
| call, detect, positive_result, screen (scoring) | e04.cpp full replay over steps.json | 32609b617 | not given | e04.md |
| screen (reference files) | step list (same bytes) | 32609b617 | not given | e04.md |
| recall_row, rate, auc_row, calibrate, primary_test, refused_listing, refusals_as_misses, outcome | e04.cpp full analysis | 32609b617 | not given | e04.md |
| tests | research.r7_equiv_e04, research.r6_e04 (oracle) | 32609b617 | not given | e04.md |
| scripts/experiments/e05/analysis.py `make_items` and the 18 rules | `mg_evidence entry step --entry E05 --step items` | f3fe6d5a5 | research.r7_equiv_e05 (generator identity) | e05.md |
| scripts/experiments/e05/analysis.py `classify`, `rate_row`, `analyze` statistics | `mg_evidence entry analyze --entry E05` | f3fe6d5a5 | research.r7_equiv_e05, research.r7_equiv_e05_failing_verdict | e05.md |
| constants | `mg_evidence entry describe --entry E05` | f3fe6d5a5 | research.r7_equiv_e05 (census) | e05.md |
| scripts/experiments/e07/analysis.py analysis functions | `mg_evidence entry analyze --entry E07` | f0b876384 | research.r7_equiv_e07 (row derived from the log's opening paragraph) | e07.md |
| scripts/experiments/e08/analysis.py `script`, `calibrate` medians, kill moments | `mg_evidence entry step --entry E08 --step calibration-scripts` and `--step history-scripts` | ec08b4ba8 | research.r7_equiv_e08 | e08.md |
| scripts/experiments/e08/analysis.py `recover` classification, `analyze` statistics | `mg_evidence entry analyze --entry E08` | ec08b4ba8 | research.r7_equiv_e08, research.r7_equiv_e08_failing_verdict | e08.md |
| constants | `mg_evidence entry describe --entry E08` | ec08b4ba8 | research.r7_equiv_e08 (census) | e08.md |
| scripts/experiments/e09/analysis.py `composite_row`, `per_metric`, `icc_row`, `analyze` | `mg_evidence entry analyze --entry E09` | f3fe6d5a5 | research.r7_equiv_e09, research.r7_equiv_e09_failing_verdict | e09.md |
| constants | `mg_evidence entry describe --entry E09` | f3fe6d5a5 | research.r7_equiv_e09 (census) | e09.md |
| scripts/experiments/e10/analysis.py `request`, `campaign` | `mg_evidence entry step --entry E10 --step campaigns` | f3fe6d5a5 | research.r7_equiv_e10 | e10.md |
| scripts/experiments/e10/analysis.py `pass_rate`, `events`, `shares`, `contrast`, `raw_table`, `analyze` | `mg_evidence entry analyze --entry E10` | f3fe6d5a5 | research.r7_equiv_e10, research.r7_equiv_e10_failing_verdict | e10.md |
| constants and deviation notes | `mg_evidence entry describe --entry E10` | f3fe6d5a5 | research.r7_equiv_e10 (census) | e10.md |
| scripts/experiments/e11/analysis.py `pools` | `mg_evidence entry step --entry E11 --step pools` | f3fe6d5a5 | research.r7_equiv_e11 | e11.md |
| scripts/experiments/e11/analysis.py `rank_cell`, `pool_pass` classification, `census_pool`, `tau`, `non_dominated`, `analyze` | `mg_evidence entry analyze --entry E11` | f3fe6d5a5 | research.r7_equiv_e11, research.r7_equiv_e11_failing_verdict | e11.md |
| constants | `mg_evidence entry describe --entry E11` | f3fe6d5a5 | research.r7_equiv_e11 (census) | e11.md |
| scripts/experiments/e13/analysis.py classify, parity, cost_table, paper_comparison, share, call_class | mg_evidence entry analyze --entry E13 (tools/evidence/entries/e13.cpp) | 65c5c7493 | MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e13, research.r6_e13, research.r6_e13_loader_parity | e13.md |
| missing_local_sources | stays in corpus.py (called by the step list) | 65c5c7493 | MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e13, research.r6_e13, research.r6_e13_loader_parity | e13.md |
| scripts/r6/corpus/loader.py (as named in the entry) | studio corpus census\|read (MG-913) | 65c5c7493 | MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e13, research.r6_e13, research.r6_e13_loader_parity | e13.md |
| scripts/experiments/e14/analysis.py discover, cell_args, mock_script | entry step --step grid | 7a2c44746 | MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e14, research.r6_e14 | e14.md |
| observe, judge, classify, columns, outcome | mg_evidence entry analyze --entry E14 (tools/evidence/entries/e14.cpp) | 7a2c44746 | MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e14, research.r6_e14 | e14.md |
| cell loop | step list | 7a2c44746 | MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e14, research.r6_e14 | e14.md |
| scripts/experiments/e15/analysis.py pe_imports, import_diagnostic, run_unit (rows), analyze (census, outcome) | mg_evidence entry analyze --entry E15 | 346fe6c11 | MG-948 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e15, research.r6_e15, research.r6_e15_entry_1..4 | e15.md |
| canary, find, discover, fill, canary_song, brief_text | entry step --step plan (tools/evidence/entries/e15.cpp) | 346fe6c11 | MG-948 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e15, research.r6_e15, research.r6_e15_entry_1..4 | e15.md |
| file writes and polled calls | step list | 346fe6c11 | MG-948 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e15, research.r6_e15, research.r6_e15_entry_1..4 | e15.md |
| scripts/experiments/e17/analysis.py `realise`, `boundary_rows`, `density`, `seed_values`, `song_table`, `overlap_block` | `mg_evidence entry analyze --entry E17` (e17.cpp) | b1f9ac790 | research.r7_equiv_e17 (S raw table, P identical) | e17.md |
| scripts/experiments/e17/analysis.py `primary_block`, `grade`, `defined_only`, `bounds`, `secondaries`, `strata_block`, `raw_table`, outcome | `mg_evidence entry analyze --entry E17` | b1f9ac790 | research.r7_equiv_e17 | e17.md |
| scripts/experiments/e17/analysis.py `plan_scan`, `transition_engines`, `plan_engines`, `variant_set`, `exploratory`, `manipulation_check` | `mg_evidence entry analyze --entry E17` | b1f9ac790 | research.r7_equiv_e17 (exploratory, tampered, no_counts) | e17.md |
| scripts/experiments/e17/analysis.py `studio_route`, the scored-songs decision | `mg_evidence entry step --entry E17 --step route\|scored` | b1f9ac790 | research.r7_equiv_e17 (route, P call sequences) | e17.md |
| scripts/experiments/e17/analysis.py constants | `mg_evidence entry describe --entry E17` | b1f9ac790 | research.r7_equiv_e17 (census) | e17.md |
| scripts/experiments/e26/analysis.py classify, content, writers, compare_pair, release_problems, not_run_of, stage_times, control_check (verdict part), judge | mg_evidence entry analyze --entry E26 (tools/evidence/entries/e26.cpp) | 7a2c44746 | MG-948 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e26, research.r6_e26 | e26.md |
| run_arm, control copies | step list (scripts/experiments/e26/analysis.py) | 7a2c44746 | MG-948 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e26, research.r6_e26 | e26.md |
| scripts/experiments/e29/analysis.py `summary`, `best_trace`, `auc`, `first_full`, `stop_index`, RULES | `mg_evidence entry analyze --entry E29` (e29.cpp `Reader::summary`, trace and stop-rule code); cross-checked against `studio auto log --trace` | cf73d7a7c | research.r7_equiv_e29 (T016, S and P identical) | e29.md |
| scripts/experiments/e29/analysis.py `run_arm` reading, guards, faults, repair-vs-resample, McNemar, raw table, primary and secondaries, outcome | `mg_evidence entry analyze --entry E29` | cf73d7a7c | research.r7_equiv_e29 | e29.md |
| scripts/experiments/e29/analysis.py constants, DEVIATIONS | `mg_evidence entry describe --entry E29` | cf73d7a7c | research.r7_equiv_e29 (census) | e29.md |
| (new) tie count of the E29 primary | `mg_evidence tables` numbers `E-29/ties_*` | cf73d7a7c | tools/evidence/tables.cpp | e29.md |
| scripts/experiments/e31/analysis.py | step list + tools/evidence/entries/e31.cpp | be00b2c31 | not stated in the row | e31.md |
| folds, related, catalog_commands, route_missing | e32.cpp route stage (`--stage route`) | 32609b617 | research.r7_equiv_e32, research.r6_e32 (oracle) (tests row) | e32.md |
| call, album, pair_entry, ratios, scored, build_pairs, part2 | step list (calls) + e32.cpp replay over steps.json | 32609b617 | research.r7_equiv_e32, research.r6_e32 (oracle) (tests row) | e32.md |
| calibrate, rate, t_interval, primary_p, part2_summary, not_estimable, grade | e32.cpp full stage | 32609b617 | research.r7_equiv_e32, research.r6_e32 (oracle) (tests row) | e32.md |
| scripts/experiments/e34/analysis.py (arm_report, tally, analyze) | `mg_evidence entry analyze --entry E34` | bb4ffe063 | research.r7_equiv_e34, research.r7_equiv_e34_failing_verdict, research.r6_e34 (oracle) | e34.md |
| scripts/experiments/e35/analysis.py (norm, interval, row, add, analyze) | `mg_evidence entry analyze --entry E35` | c9249abbb | research.r7_equiv_e35, research.r7_equiv_e35_failing_verdict, research.r6_e35 (oracle) | e35.md |
| scripts/experiments/e36/analysis.py (run_probes, message_count, cases_of, false_trips, content_sha, analyze) | `mg_evidence entry analyze --entry E36` | c1c244785 | research.r7_equiv_e36, research.r7_equiv_e36_failing_verdict, research.r6_e36 (oracle) | e36.md |
| declaration, spec_class, summarise, zero_differences, analyse, primaries, source, analyze | tools/evidence/entries/e39.cpp (`entry analyze --entry E39`), MG-942 | d754d2101 | research.r7_equiv_e39 | e39.md |
| stats.multiverse_dimensions / analyse_specification (zero_differences) | mg::xstats::multiversePreregistered, analyseSpecificationRow (src/analysis/experiment_stats_multiverse.cpp) | d754d2101 | research.r7_equiv_e39 | e39.md |
| tests | research.r7_equiv_e39, research.r6_e39 (oracle) | d754d2101 | research.r7_equiv_e39 | e39.md |
| scripts/experiments/e41/analysis.py (state, census_call, components, tally, analyze) | `mg_evidence entry analyze --entry E41` | aab571e1d | research.r7_equiv_e41, research.r7_equiv_e41_failing_verdict, research.r6_e41 (oracle) | e41.md |
| scripts/experiments/e42/analysis.py (set check, comparison, rates, mock summary, outcome) | `mg_evidence entry analyze --entry E42` (+ `entry step --step set/pair-fields`) | 32609b617 | research.r7_equiv_e42, research.r7_equiv_e42_failing_verdict, research.r6_e42 (oracle) | e42.md |
| scripts/experiments/e43/analysis.py (analysis) | tools/evidence/entries/e43.cpp + include/midigenesis/analysis/level_summary.h | e78ff5677 | research.r7_equiv_e43 | e43.md |
| scripts/experiments/e43/analysis.py (calls) | scripts/experiments/e43/analysis.py (step list) | e78ff5677 | research.r7_equiv_e43 | e43.md |
| scripts/experiments/e44/analysis.py analysis functions | `mg_evidence entry analyze --entry E44` | f0b876384 | research.r7_equiv_e44 (row derived from the log's opening paragraph) | e44.md |
| scripts/experiments/e46/analysis.py (slope, void_reasons, analyze) | `mg_evidence entry analyze --entry E46` | fdb492417 | research.r7_equiv_e46, research.r7_equiv_e46_failing_verdict, research.r6_e46 (oracle) | e46.md |
| scripts/experiments/e47/analysis.py (differences, tests, secondaries, raw table, outcome) | `mg_evidence entry analyze --entry E47` (+ `entry step --step notes`) | 32609b617 | research.r7_equiv_e47, research.r7_equiv_e47_failing_verdict, research.r6_e47 (oracle) | e47.md |
| scripts/experiments/e48/analysis.py (verdicts, tallies, stage 2, consistency, outcome) | `mg_evidence entry analyze --entry E48` (+ `entry step --step set/stage1/texts/critic`) | 32609b617 | research.r7_equiv_e48, research.r7_equiv_e48_failing_verdict, research.r6_e48 (oracle) | e48.md |
| scripts/experiments/e49/analysis.py (census, classes, summaries, outcome) | `mg_evidence entry analyze --entry E49` | 32609b617 | research.r7_equiv_e49, research.r7_equiv_e49_failing_verdict, research.r6_e49 (oracle) | e49.md |
| catalog check | e50.cpp `catalog` stage | c237b0307 | research.r7_equiv_e50 | e50.md |
| registry sort, build_items (seeding, first_error, apply_fix, safe) | e50.cpp `codes`, `seed`, `reachable`, `items` stages and the full replay | c237b0307 | research.r7_equiv_e50 | e50.md |
| paired, raw_table, contrast, mcnemar, rates, outcome | e50.cpp full analysis | c237b0307 | research.r7_equiv_e50 | e50.md |
| tests | research.r7_equiv_e50, research.r6_e50 (oracle) | c237b0307 | research.r7_equiv_e50 | e50.md |
| scripts/experiments/e51/analysis.py (scoring, controls, kappa, disagreements, outcome) | `mg_evidence entry analyze --entry E51` (+ `entry step --step passages`) | 32609b617 | research.r7_equiv_e51, research.r7_equiv_e51_failing_verdict, research.r6_e51 (oracle) | e51.md |
| the in-process exhaustive detector (validity / fixture generator import) | mg_core `detectV1` inside `entry analyze` | 32609b617 | same | e51.md |
| scripts/experiments/e52/analysis.py | step list + tools/evidence/entries/e52.cpp | de64ad037 | missing | e52.md |
| loader filter, brief_targets | e56.cpp `plan` stage (cells with brief text, A4 cells) | 32609b617 | missing | e56.md |
| realise_and_score, a4_rows (calls) | step list (same argv) | 32609b617 | missing | e56.md |
| verdicts, passes, prompt_means, rate, pairing, a4_rows (rows), census, X8, outcome | e56.cpp full analysis | 32609b617 | missing | e56.md |
| tests | research.r7_equiv_e56, research.r6_e56 (oracle) | 32609b617 | missing | e56.md |
| scripts/experiments/e57/analysis.py `realised`, `judge`, rows, comparisons, shuffled control, key misses, genre, by-construction, X8, outcome | `mg_evidence entry analyze --entry E57` (e57.cpp, attributes_common.h) | 5059fac07 | research.r7_equiv_e57 (P, S identical) | e57.md |
| scripts/experiments/e57/analysis.py `derangement` | attributes_common.h `derangement` (Sattolo over PyRandom) | 5059fac07 | research.r7_equiv_e57 (shuffled control identical) | e57.md |
| scripts/experiments/e57/analysis.py constants, DEVIATIONS | `mg_evidence entry describe --entry E57` | 5059fac07 | research.r7_equiv_e57 (census) | e57.md |
| scripts/experiments/e57/analysis.py `random_plan`, corpus loading, source check | unchanged in the step list (input preparation deciding the calls) | 5059fac07 | research.r7_equiv_e57 (call log) | e57.md |
| loader filter, accepted cells, seeds | e58.cpp `plan` stage | 32609b617 | missing | e58.md |
| realise, metrics and adherence calls | step list (same argv) | 32609b617 | missing | e58.md |
| words, drift rows, causes, constructs, funnel, variance_split, outcome | e58.cpp full analysis | 32609b617 | missing | e58.md |
| tests | research.r7_equiv_e58, research.r6_e58 (oracle) | 32609b617 | missing | e58.md |
| scripts/experiments/e59/analysis.py `write_smf`, `make_control`, `triad`, `shape` | `studio lab control --kind constant\|arpeggio\|random --like REF.mid --seed S --out F.mid` (MG-919) | f2c422deb | research.r7_equiv_e59 (pins S and I) | e59.md |
| scripts/experiments/e59/analysis.py `failed`, `realise`, `score`, `composite_of`, `directions` | `mg_evidence entry analyze --entry E59` (tools/evidence/entries/e59.cpp `Run`) | f2c422deb | research.r7_equiv_e59 (P failure records) | e59.md |
| scripts/experiments/e59/analysis.py `rank_auc`, `separation`, `table`, `analyze` outcome | `mg_evidence entry analyze --entry E59` (e59.cpp `rankAuc`, `Stats::separation`, `table`, `analyze`) | f2c422deb | research.r7_equiv_e59 (S identical) | e59.md |
| scripts/experiments/e59/analysis.py constants, DEVIATIONS, RAW_TABLE_NOT_REPRESENTABLE | `mg_evidence entry describe --entry E59` | f2c422deb | research.r7_equiv_e59 (census) | e59.md |
| scripts/experiments/e60/analysis.py case rows, rates, codes, per-workspace tables, outcome | `mg_evidence entry analyze --entry E60` | 7a2c44746 | MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e60, research.r6_e60 | e60.md |
| case-set check and edit plan | `entry step --step cases\|plan` (tools/evidence/entries/e60.cpp) | 7a2c44746 | MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e60, research.r6_e60 | e60.md |
| per-case loop | step list | 7a2c44746 | MG-947 commits on feat/mg-947-948-migration-wave7, CTest research.r7_equiv_e60, research.r6_e60 | e60.md |
| scripts/experiments/e63/analysis.py `realise` (row part), `verdicts`, prompt rows, misses | `mg_evidence entry analyze --entry E63` (e63.cpp, attributes_common.h) | 9669cef1e | research.r7_equiv_e63 (P, S identical) | e63.md |
| scripts/experiments/e63/analysis.py derangement, secondaries, Holm, primary bootstrap, MDE, outcome | `mg_evidence entry analyze --entry E63` | 9669cef1e | research.r7_equiv_e63 | e63.md |
| scripts/experiments/e63/analysis.py constants, DEVIATIONS, RAW_TABLE_NOT_REPRESENTABLE | `mg_evidence entry describe --entry E63` | 9669cef1e | research.r7_equiv_e63 (census) | e63.md |
| scripts/experiments/e63/analysis.py holdout check, sealed lookup, `brief_attrs`, `text_attrs`, E57 recorded read | unchanged in the step list (input preparation deciding the calls) | 9669cef1e | research.r7_equiv_e63 (call log) | e63.md |
| scripts/experiments/e64/analysis.py analysis functions | `mg_evidence entry analyze --entry E64` | f0b876384 | research.r7_equiv_e64 (row derived from the log's opening paragraph) | e64.md |
| scripts/experiments/e65/analysis.py (discover, retarget, realise, rate, analyze) | `mg_evidence entry analyze --entry E65`, `entry step --entry E65 --step presets` | 9902d664c | research.r7_equiv_e65, research.r7_equiv_e65_failing_verdict, research.r6_e65 (oracle) | e65.md |
| scripts/experiments/e06/analysis.py `bar_ticks`, `geometry`, `windows`, `lock_window`, `far`, `pick`, `concurrent_target`, `case_changes`, `rt_setup` | `mg_evidence entry step --entry E06 --step plan` (e06.cpp) | 2d27b35b2 | research.r7_equiv_e06 (pinned geometry, P, S) | e06.md |
| scripts/experiments/e06/analysis.py `cli_apply`, `mcp_apply`, `run_pair`, `present`, `locked_material`, `lock_id_of`, `refusal_class` | `mg_evidence entry analyze --entry E06` | 2d27b35b2 | research.r7_equiv_e06 (P scenarios, refusal classes) | e06.md |
| scripts/experiments/e06/analysis.py `rate`, `false_refusal`, `summarize`, outcome | `mg_evidence entry analyze --entry E06` | 2d27b35b2 | research.r7_equiv_e06 (result identity) | e06.md |
| scripts/experiments/e06/analysis.py `make_cases`, cases.json check | `studio lab lock-cases --mode e06` + `entry step --step cases` | 2d27b35b2 | research.r7_equiv_e06 (lock-cases equals cases.json) | e06.md |
| scripts/experiments/e06/analysis.py constants | `mg_evidence entry describe --entry E06` | 2d27b35b2 | research.r7_equiv_e06 (census) | e06.md |

## Open items

Deviation-log items (research wrote them; the owner approved them as one row, "approve" 2026-12-08, appended in 643e27ab7 to docs/lab/paper/v2/deviation-log.md and as item 26 of docs/lab/paper/deviations.md):

- D1 (E03): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: pinned behaviour "ENERGY tests on non-R6-004 fixtures" (deviation-log row 38) is not named in the log. Closed in the log (MG-962 follow-up, 2026-12-08): e03.md addendum names the pinned behaviour and where the new side proves it (research.r7_equiv_e03, tests/r6/e03/test_e03_entry.py:91-116, energy at 0.0, 0.5, 1.0 on rock.mgl and a synthetic plan; MG-894 fix tests core.r6_energy_velocity_monotone and cli.r6_energy_velocity_export on tests/fixtures/mgl/energy); research checks the addendum, then the row may be re-set by the verdict rules.
- D2 (E04): condition 8, unproven means deviation; M-4 holds. Reasons: not yet proven: D with every song, transform and level is not run by the CTest (too many real studio calls); bounded D run and P cases cover every branch; proposed follow-up: one manual run; condition 10: no key table with emitter citations in the log. Condition 10 part closed in the log (MG-962 follow-up, 2026-12-08): e04.md addendum holds the key table with emitter citations (catalog, corpus read, labels.json, lab detect, screen, refusal error code). Still open: the full D run (one manual run), so the item stays a deviation reason.
- D3 (E07): research ruling 2026-12-08 (7528259ff): accepted as a declared difference (stricter reader, planted only; limitation, sentence in the proposed deviation-log row). condition 8, unproven means deviation; M-4 holds. Reasons: not yet proven: Rule-driven reader differences awaiting research sign-off: wrong chunk length and a data byte without running status at a track start are refused by the studio reader (exit 5, run not_run) where the old reader counted lost notes or accepted; planted only, studio never writes such files.
- D4 (E08): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: condition 5: no old-raise map in the log.
- D5 (E13): condition 8, unproven means deviation; M-4 holds. Reasons: not yet proven: I-class census-count check on the recorded corpus not run: the recorded MG-286/375/642 sources are being regenerated (deviation item 23); to run through studio corpus census on the recorded root, comparing per-source call counts and manifest hashes only.
- D6 (E14): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: condition 5: no old-raise map in the log.
- D7 (E15): condition 8, unproven means deviation; M-4 holds. Reasons: not yet proven: C22 reading of the four emitted keys not ported (C22 not on main at the branch base); follow-up when C22 lands; not yet proven: Slot-build note: toolsafety fuzz on the canary copy of main-01 ends in stack overflow on the slot's Ninja build (dry runs of research.r6_e15_entry_1..4 end not_estimable); same record from the oracle; to be rechecked on the batch gate build; not yet proven: Known flake not chased: the poller self-test can miss bound-only sockets under load; the C22 items of the pinned behaviours are not ported (C22 was not on main at the branch base).
- D8 (E17): condition 8, unproven means deviation; M-4 holds. Reasons: not yet proven: T015 (record = studio lab seam-table for the same plan, seed and mode) not implemented: under R1 the record is internal to entry analyze; follow-up proposed (entry step --step record for the test, or compare seam-table rows with raw.json); the checklist classes D (31 passages) and I (R6-004 seam rows) are not used; T015 (record vs `studio lab seam-table`) is open.
- D9 (E31): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: condition 5: no old-raise map in the log.
- D10 (E32): condition 8, unproven means deviation; M-4 holds. Reasons: not yet proven: D estimate not proven: the real catalog lacks the routes E32 needs (lab plant transform enum, album add-track --mgl, auto album --guard), so the real D run ends not_run route_missing old and new identical; follow-up product change then the D run on the same root; not yet proven: A raising statistic (R8) is not reachable from E32 inputs; the runner end is checked instead (raising_cases).
- D11 (E39): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: pinned behaviour C13 (8 of 17 coverage) is not named in the log; the old test research.r6_e39 asserts it on the oracle only. Closed in the log (MG-962 follow-up, 2026-12-08): e39.md addendum names C13 and where the new side asserts it (research.r6_e39 now fixture-fed on mg_evidence, test_e39.cpp:202-205 and 268-286; the nine RAW_TABLE_NOT_REPRESENTABLE describe constants in tools/evidence/entries; the eight sources' raw-table checks); it states that no single test counts 8 of 17 over the real registry; research checks the addendum.
- D12 (E42): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: the log does not state that the class I diff prints no field value.
- D13 (E43): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: condition 10: no key table with emitter citations in the log. Closed in the log (MG-962 follow-up, 2026-12-08): e43.md addendum holds the key table of `validity levels` with emitter citations (src/cli/studio_validity.cpp, src/analysis/transform_suite_constructs.cpp) and the new read sites (e43.cpp:192-205); research checks the addendum.
- D14 (E44): condition 8, unproven means deviation; M-4 holds. Reasons: pinned behaviour "480 rows in 24 clusters" is not stated in the log; the old test research.r6_e44 asserts it on the oracle only.
- D15 (E48): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: the log does not name MG-940 W5 or the residual-Python list of the pinned behaviours.
- D16 (E49): research ruling 2026-12-08 (7528259ff): not met; remedy: a test-mode seed base off the registered lists, refused in registered mode (engineering, in the Round 7 lead sweep); disclosure of the on-list bounded runs. condition 8, unproven means deviation; M-4 holds. Reasons: the log does not state that the fuzz seeds are off the registered seed lists. Left open (MG-962 follow-up, 2026-12-08): the e49.md addendum shows the fuzz seeds are SEED0 + k with SEED0 20261203 fixed (e49.cpp:78; analysis.py:44, 60), which is on tests/fixtures/r6/manifest.json run_seeds (lines 13-24); the fixture-fed research.r6_e49 records only simulated replies and refuses an on-list capture seed (E49-S01, test_e49.cpp:33-53), but the real-binary D run of research.r7_equiv_e49 and research.r6_e49_dry_run call `mgl fuzz` with on-list seeds on development documents. Needs a test-only seed base or research's ruling.
- D17 (E50): condition 8, unproven means deviation; M-4 holds. Reasons: not yet proven: S with the full code registry and RESAMPLES 200 is not run by the CTest; run once by hand on 2026-12-08 with old and new identical (not an estimate of record); condition 10: no key table with emitter citations in the log. Condition 10 part closed in the log (MG-962 follow-up, 2026-12-08): e50.md addendum holds the key table with emitter citations (catalog, mgl diagnostics --list and --explain, mgl validate --fixes, mgl repair). Still open: the full-S run stays the stated note (CTest does not run it; one hand run identical), so the item stays a deviation reason.
- D18 (E51): condition 8, unproven means deviation; M-4 holds. Reasons: the 2 known dev-label defects (FR-018, L14) and the planted pe = 1 / no-pairs cases are not in the log. Partly closed in the log (MG-962 follow-up, 2026-12-08): the e51.md addendum lists the two defect passages (hn.seventh_held_chord_tone-chorale-k00maj-0180 and -k01min-0183) and the cases that read them (perfect, limit-2; per-rule.json and disagreements.json byte-identical old and new), and the kappa port with its no-pairs and pe = 1 branches (e51.cpp:187-200, test E51-154). Left open: no test names the two passages or asserts their rows, and no P case is planted for pe = 1 or for no pairs (equiv_m4.py:461-467 has none); two planted agreement cases are needed.
- D19 (E52): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: condition 5: no old-raise map in the log.
- D20 (E56): condition 8, unproven means deviation; M-4 holds. Reasons: not yet proven: I (the regenerated MG-286 corpus) not compared until X38 lands; P and D cover every branch; condition 10: no key table with emitter citations in the log.
- D21 (E57): research ruling 2026-12-08 (7528259ff): class I comparison declined before the freeze; stated limitation. condition 8, unproven means deviation; M-4 holds. Reasons: not yet proven: class I comparison of realised SMF of recorded cells of record proposed to research; needs MG-907 class I rules and research's go-ahead; not part of this record; condition 5: no old-raise map in the log.
- D22 (E58): condition 8, unproven means deviation; M-4 holds. Reasons: not yet proven: I (the regenerated MG-286/375/642 corpus) not compared until X38 lands; P and D cover every branch; condition 10: no key table with emitter citations in the log.
- D23 (E60): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: condition 10: no key table with emitter citations in the log; condition 5: no old-raise map in the log. Closed in the log (MG-962 follow-up, 2026-12-08): the old-raise map is the e60.md addendum of b2c53f5a3, and addendum 2 adds the key table with emitter citations (info, snapshot kept file, edit apply) and checks the map against the current tree (adds the required steps.json `workspaces` throw at e60.cpp:276); research checks both addenda.
- D24 (E63): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: condition 5: no old-raise map in the log; prompt_attributes.json of the pinned behaviours is not named in the log.
- D25 (E64): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: the edec00ca4 card_inputs format-loss rule is not named in the log (old test research.r6_e64 asserts it on the oracle only).
- D26 (E65): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: condition 5: no old-raise map in the log.
- D27 (E06): CLOSED (research check 2026-12-08, 7528259ff: closed in the log; row re-set to pass, no deviation-log sentence). Was: condition 8, unproven means deviation; M-4 holds. Reasons: condition 6: a failure-path case is missing (no `not_run` case named); condition 5: no old-raise map in the log.

Other open items:

- Path-map conflicts: none found (no function has two different proposed commands). Logs that gave rows as prose
  (E13, E14, E15, E26, E52, E60) were split into rows; research checks the split.
- Checklist section 2 input classes differ from the logs for E02, E05, E08, E10, E14, E36, E41, E47, E48, E49 (the logs
  add S or P inputs, which condition 3 allows); research confirms.
- E36, E41, E46: the no-release-binaries path is ported but not exercised (lead decision 2026-12-08); listed, not a
  deviation reason.
- E04 log: the `inputs_read` design note and the 2026-12-08 section disagree; the 2026-12-08 section is current.

## Research checks at merge

- The path-map rows above, against the logs and the code (commit on the `Path-map commit:` line).
- Each entry row against its log at the log commit: inputs with classes, per-field verdicts, failure paths, pinned
  tests and verdict; the proposed deviation-log rows D1..Dn.
- `freeze --check` OK at the report's revision; registration files byte-unchanged.
- The orchestration section (its own "Research checks at merge").
- When all hold: research commits the deviation-log rows, engineering replaces each "proposed" reference and sets
  `Report status: complete`.

