# Tasks: Per-genre and all-genre metric statistics from the Lakh scores (MG-3705)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md in
`specs/3705-mg-3705-lakh-genre-statistics/`

**Start condition**: implementation (T001 onward) waits until MG-3704 is reported done: corpus.tsv with the
`artist_key` and `fold` columns, selection.json (`mg.lakh.selection.v1`) and the stage 1 table exist. If MG-3704's final
column names differ from contracts/lakh-score-table.md, record a wording note first (no behaviour change).

**Tests**: requested (spec SC-002..SC-004). Every test generates its own synthetic inputs (made-up ids, artists and
values) in its binary folder; no test reads MidiGenesis-tmp or the dataset (FR-003).

**Builds and tests**: only through the build/test tokens at below-normal priority, Release agent preset, `-j 8`; check
`.claude/worktrees/build-tokens/QUIET` first (CLAUDE.md).

## Phase 1: Setup

- [X] T001 Merge current main into the branch and confirm MG-3704's corpus.tsv header, selection.json schema and MG-3703 table header against specs/3705-mg-3705-lakh-genre-statistics/contracts/lakh-score-table.md
- [X] T002 Add `lakh_stats.cpp` and `lakh_stats_commands.cpp` to `mg_evidence_lib` in tools/evidence/CMakeLists.txt and register the `lakh-stats` command in tools/evidence/commands.h and tools/evidence/main.cpp
- [X] T003 Create tests/evidence/lakh_stats/CMakeLists.txt (one test program `lakh_stats_test` linking mg_evidence_lib) and add `add_subdirectory(lakh_stats)` to tests/evidence/CMakeLists.txt


Implementation note (2026-12-18): the test program is tests/evidence/lakh_stats/test_lakh_stats.cpp, built as
`mg_evidence_lakh_stats_test` and registered inline in tests/evidence/CMakeLists.txt (the folder's existing pattern)
rather than in a separate lakh_stats/CMakeLists.txt; the command is registered in tools/evidence/commands.cpp. The
reordered-rows determinism case compares everything but the input hashes (reordered rows are different input bytes,
so `inputs.*_sha256` differ by design). Like every `evidence.*` test, the four tests carry the `full` label
(tests/gate_scope.cmake), so CI runs them and the product gate does not.

## Phase 2: Foundational (blocks every story)

- [X] T004 Declare the data types of data-model.md (CorpusRow, ScoreRow, KeptFile, Population, GenreBlock, Rotation) and the pure-function interface in tools/evidence/lakh_stats.h; `fold` "0..4, read, never recomputed", `artist_key` "read, never recomputed (R4)"
- [X] T005 Write the synthetic input generator in tests/evidence/lakh_stats/lakh_stats_test.cpp: corpus.tsv, selection.json, stage 1 and stage 2 tables, CD2C, CD2, Last.fm export and a planted rules file, with sizes set per case (99, 100, 199, 200 files per genre), made-up ids `TRSYN…`, made-up artist keys and deterministic metric values
- [X] T006 Implement the readers in tools/evidence/lakh_stats.cpp: corpus.tsv and tables by header name (contracts/lakh-score-table.md), selection.json (schema check), CD2C/CD2 (`#` lines skipped, `track<TAB>label[<TAB>minority]`), Last.fm export (`tid<TAB>tag<TAB>val`)
- [X] T007 Implement the join and input checks in tools/evidence/lakh_stats.cpp: corpus path = table `file`, same set, no repeated path (`lakh.join`); one `scorer_sha256` (`lakh.scorer`); fold in 0..4, non-empty key, one fold per key (`lakh.fold`); rows not `ok` counted `score_failed` (FR-007, FR-008, FR-010, FR-025)
- [X] T008 Implement the canonical output in tools/evidence/lakh_stats.cpp: `dumps(v, Form::Pretty)`, statistics rounded half-away-from-zero to 6 decimals, `-0` as `0`, `null` for missing (FR-023, research R10); write through a temporary file renamed into place

## Phase 3: User Story 1 - Per-genre ranges (P1) MVP

**Goal**: every CD2C genre gets status, tier set, counts, thin flag, quantiles, CIs, rotations, Spearman matrix and lead median-pitch P50 (MG-3706 FR-002 fields).
**Independent test**: `evidence.lakh_stats_rules` on the synthetic inputs matches hand-computed values.

- [X] T009 [US1] Write the rules cases in tests/evidence/lakh_stats/lakh_stats_test.cpp (mode `rules`): T1/T2/T3 precedence; CD2 minority kept in T2 and counted; T3 at 2 vs 3 labelled tracks and 69% vs 70%; statuses at 99, 100, 199, 200 files; profile tier T1 vs T1+T2 vs T1+T2+T3; descriptive tier = smallest set reaching 100; T1-only beside when n_T1 >= 100; thin = status != profile; quantile type 7 values on known values; fewer than 2 known values gives `null`; all five rotations (rotation r holds out fold r) with `n_fit`, `heldout_known`, `heldout_below_p5`, `heldout_above_p95`; `fit_too_small` when a fit set is under 100; `unknown_share` and `mode_share` values; Spearman with ties and the 100-joint-known floor; `lead_median_pitch_p50` present, and null without the column; `computed_utc` and `lead_rule` copied from the arguments; every MG-3706 FR-002 field name present for an eligible genre
- [X] T010 [US1] Implement tier assignment in tools/evidence/lakh_stats.cpp: T1 CD2C, T2 CD2 majority, T3 artist majority over corpus.tsv files (at least 3 T1/T2-labelled tracks, one label at least 70%), the label list read from the CD2C file, the multi-label artist-key count (FR-011, FR-012, research R6)
- [X] T011 [US1] Implement genre status and tier set selection in tools/evidence/lakh_stats.cpp: profile (smallest set reaching 200), descriptive (100-199, smallest set reaching 100), count_only (< 100), `n_by_tierset`, `thin`, `expected_tierset` (Rock, Pop, Country T1; Electronic, RnB T1+T2; Metal descriptive; others null) (FR-013..FR-015, SC-005)
- [X] T012 [US1] Implement population statistics in tools/evidence/lakh_stats.cpp: per metric `n_known`, `n_unknown`, `unknown_share`, `mode_share`, `p5`..`p95` with `quantile7` (`quantile_rule: hyndman_fan_7`), CIs as `p5_ci`..`p95_ci`; cluster bootstrap over artist keys, 2,000 resamples, 95% percentile interval via `limits`, seed = first 8 bytes of sha256("3705:" + population + "|" + metric), five quantiles per resample from one sort (FR-016, FR-017, research R3)
- [X] T013 [US1] Implement rotations in tools/evidence/lakh_stats.cpp: for r in 0..4 hold out fold r and fit on the other four (`rotation`, `held_out_fold`, `fit_folds`, `n_fit`), held-out n, per metric `heldout_known`, `heldout_below_p5`, `heldout_above_p95`, `fit_too_small` under 100 (FR-018)
- [X] T014 [US1] Implement `spearman` for eligible genres in tools/evidence/lakh_stats.cpp: every metric pair "a|b" (a < b, byte order), average ranks for ties, over rotation 0 fit files with both values known, null under 100 such files or a constant side (FR-026)
- [X] T015 [US1] Implement `lead_median_pitch_p50` (P50 of corpus.tsv's optional `lead_median_pitch` over rotation 0 fit files, null if the column is absent or fewer than 100 known) and per-metric `lead_rule` from `--lead-rule` in tools/evidence/lakh_stats.cpp (FR-027)
- [X] T016 [US1] Register `evidence.lakh_stats_rules` in tests/evidence/lakh_stats/CMakeLists.txt (timeout 60) and make it pass

## Phase 4: User Story 2 - All-genre statistics and corpus accounting (P1)

**Goal**: the all-genre block, the optional `all_lakh_full` block and the copied selection counts.
**Independent test**: selection counts equal selection.json; all-genre n = corpus rows with `ok` table rows.

- [X] T017 [US2] Add cases to tests/evidence/lakh_stats/lakh_stats_test.cpp (mode `rules`): selection block equals the planted selection.json plus `score_failed`; failed rows excluded from every population; all-genre covers labelled and unlabelled files with `by_tier`; `all_lakh_full` holds stage 1 + stage 2 `ok` rows with `bootstrap_unit: file` and is absent without `--rest-table`
- [X] T018 [US2] Implement the selection, all-genre and `all_lakh_full` blocks in tools/evidence/lakh_stats.cpp (FR-009, FR-019)

## Phase 5: User Story 4 - Byte identity and no per-song data (P1)

**Goal**: identical bytes on rerun; no identifier anywhere.
**Independent test**: `evidence.lakh_stats_determinism`, `evidence.lakh_stats_no_per_song`, `evidence.lakh_stats_refusals`.

- [X] T019 [P] [US4] Write mode `determinism` in tests/evidence/lakh_stats/lakh_stats_test.cpp: two runs of the command on the same synthetic inputs give equal bytes; a reordered (same-content) corpus.tsv gives equal bytes
- [X] T020 [P] [US4] Write mode `no_per_song` in tests/evidence/lakh_stats/lakh_stats_test.cpp: the output, stdout and every refusal message contain none of the synthetic paths, MD5s, track ids or artist keys
- [X] T021 [P] [US4] Write mode `refusals` in tests/evidence/lakh_stats/lakh_stats_test.cpp: each code of contracts/lakh-stats-command.md (`lakh.usage` including a malformed `--computed-utc`, `lakh.io`, `lakh.rules`, `lakh.columns`, `lakh.join`, `lakh.scorer`, `lakh.fold`, `lakh.output_exists`) with its exit code and no output file left behind
- [X] T022 [US4] Implement argument parsing, the rules check (the frozen part, sections 1-9 before the blank line preceding `## 10.`, hashes to `4478ee85f546857cac1aff453ad07ec7f602c4f42c8c50c44d925c0f412d1c91`; whole-file and frozen sha256 recorded), input sha256 recording, the attribution block S1261-S1264, the interpretation sentence, `--computed-utc` (required, `YYYY-MM-DDTHH:MM:SSZ`, written as `computed_utc`, FR-028) and `--lead-rule`, the stdout summary line and all refusals in tools/evidence/lakh_stats_commands.cpp (FR-001, FR-002, FR-021, FR-022, FR-025)
- [X] T023 [US4] Register `evidence.lakh_stats_determinism`, `evidence.lakh_stats_no_per_song` and `evidence.lakh_stats_refusals` in tests/evidence/lakh_stats/CMakeLists.txt and make them pass

## Phase 6: User Story 3 - Funk and industrial Last.fm sets (P2)

**Goal**: descriptive-only Last.fm sets.
**Independent test**: the conflict, top-3 and 0.5 x strongest rules on planted tracks.

- [X] T024 [US3] Add cases to tests/evidence/lakh_stats/lakh_stats_test.cpp (mode `rules`): track in both sets excluded and counted `conflict`; funk tag 4th strongest excluded; tag at 49 vs 50 of a strongest 100; fewer than 3 tags excluded; top-3 tie broken by tag text; n < 100 gives n and labels only; never a profile status; S1264 note present
- [X] T025 [US3] Implement the Last.fm block in tools/evidence/lakh_stats.cpp (FR-020, research R7, R8)

## Phase 7: Real run and record (after MG-3704 data exist)

- [ ] T026 Build mg_evidence (Release agent preset, build token, below-normal, -j 8) and run `ctest -R "^evidence\.lakh_stats_"` plus the evidence area tests through the test token; run `ctest --preset agent-ninja-product` because CMake files changed (cycle-time rule 2)
- [ ] T027 Make the Last.fm export once in MidiGenesis-tmp with the quickstart sqlite3 command (quickstart.md step 2), kept in MidiGenesis-tmp/lakh; record its sha256 and the exact command beside the result in specs/3705-mg-3705-lakh-genre-statistics/evidence/run.md (rules section 10.4)
- [ ] T028 Copy mg_evidence out of the slot build, run `lakh-stats` on the real inputs into resources/analysis/statistics/lakh-genre-statistics-v1.json and a second time into MidiGenesis-tmp; pass the same `--computed-utc` (the start time of the first run) and `--lead-rule` (the rule MG-3704 used, if any) to both runs; record both sha256 values (equal) and the wall time of each run (plan goal: within 30 minutes) in specs/3705-mg-3705-lakh-genre-statistics/evidence/run.md (SC-002)
- [ ] T029 Run the leak check of quickstart.md step 4 from MidiGenesis-tmp (1,000 corpus rows, 0 hits in the output file and in `git diff main...HEAD`) and record the count in specs/3705-mg-3705-lakh-genre-statistics/evidence/run.md (SC-003)
- [ ] T030 Record the observed vs expected tier per genre in specs/3705-mg-3705-lakh-genre-statistics/evidence/run.md and send every difference to research through the lead (SC-005); change no rule
- [ ] T031 Confirm the input table sha256 before and after the run is equal and that the diff touches no metric code (src/analysis unchanged) in specs/3705-mg-3705-lakh-genre-statistics/evidence/run.md (SC-006)
- [ ] T032 Commit resources/analysis/statistics/lakh-genre-statistics-v1.json, the code and the evidence note in scoped commits; `git diff --stat` shows no file from MidiGenesis-tmp; after it is recorded, `-v1` is never rewritten (a new run is `-v2`, FR-024)

## Dependencies

- MG-3704 done → T001. Setup (T001-T003) → Foundational (T004-T008) → US1 (T009-T016) → US2 (T017-T018) and US4
  (T019-T023) → US3 (T024-T025) → real run (T026-T032).
- US2, US3 and US4 depend on the foundation and on T012 (statistics) but not on each other's code paths.

## Parallel opportunities

- T019, T020, T021 (separate test modes in one file, written together).
- Reader work (T006) and the writer (T008) touch separate functions of one file; sequential in practice.

## Implementation strategy

MVP = US1 with the US4 tests (statuses, tiers, quantiles, byte identity, no leak); then the accounting blocks (US2), then
the Last.fm block (US3); one real run at the end, written once as `-v1`.
