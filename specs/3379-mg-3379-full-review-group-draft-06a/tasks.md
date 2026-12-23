# Tasks: MG-3379 Metric value unknown with reason and eligible count, never zero

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/metrics-detail.md
**Feature regex**: `^(backlog\.mg3379\.|cli\.studio_metrics_detail$)`
**Touched-area tests** (the screen, its readers and the metrics output):
`^(core\.r6_screen|mcp\.r6_screen|backlog\.r8_360\.|core\.r6_registry_report|cli\.r6_studio_export_originality|cli\.r6_album_duplicates|cli\.metrics_batch|cli\.analyze_all_metrics|core\.r6_studio_catalog_schema|governance\.r6_studio_catalog_docs)$`
(core.r6_screen and mcp.r6_screen use references, so they must stay green unchanged; backlog.r8_360. covers
screen_modes_check and the two originality panel GUI tests, tests/qt/CMakeLists.txt:1336-1344.)

**Planted faults** (each must make its case fail):
- `zero-for-unknown`: a detail row with status unknown and value 0 (not null) must fail every empty-song row;
- `count-mismatch`: eligible 0 beside a measured value, or eligible above 0 beside an unknown whose reason is an absence code
  (`no_...`), must fail the consistency sweep over all fixtures;
- `unlisted-reason`: an unknown explanation with no code in the table must fail (`unlisted`);
- `legacy-as-value`: showing leap_recovery's stored 1.0 as the value must fail the repeated-notes case;
- `c-major-default`: key evidence `defined` C major for the empty song must fail;
- `zero-overlap`: `max_overlap` 0 with no reference must fail the screen case;
- `default-bytes`: any change in `studio metrics` without `--detail` must fail the byte comparison against the pre-change
  output of the same fixture.

## Phase 1: Setup

- [ ] T001 Bind `mg_ledger bind MG-3379` to this folder. Re-read src/analysis/analysis.cpp:159 and 255-400,
  src/analysis/metric_interval.cpp:139-200, include/midigenesis/analysis/key_estimate.h:40-58 and
  src/analysis/originality_screen.cpp:386, 467 and 616.

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/analysis/metric_detail.h with MetricDetail, KeyEvidence and SongDetail as in
  data-model.md: "eligible (integer, or null with reason `not_counted`)", "legacy_value (the four MG-3527 metrics, when
  unknown)", status `measured` or `unknown`, key status `defined` or `undefined`. Declare `SongDetail metricDetail(const
  Composition&)` and `Json toJson(const SongDetail&)`.

## Phase 3: User Story 1 - measured or unknown, why, and on how many events (P1)

**Independent test**: the core check builds fixture songs in memory.

- [ ] T003 [US1] In src/analysis/metric_detail.cpp, add the reason table. It maps each explanation after "unknown: " (the
  `unk` and `unkLegacy` texts in analysis.cpp and the interval texts) to a code, for example "no pitched notes" to
  `no_pitched_notes`, "no chord map" to `no_chord_map`, "no on-beat notes" to `no_on_beat_notes`, "no melody track (...)" to
  `no_melody_track`, "melody shorter than five notes..." to `melody_too_short`, "fewer than two phrases..." to
  `fewer_than_two_phrases`, "no leaps" to `no_leaps`, "no pairs" to `no_pairs`, "single bar" to `single_bar`, "no sections" to
  `no_sections` and "fewer than three sections" to `fewer_than_three_sections`. Prefix matching stops at the first " (" or
  the suffix. Any other text gives `unlisted`.
- [ ] T004 [US1] Add the count table: one count kind for each of the 39 baseline and 6 interval ids (plan Design 1), computed
  from the same inputs: pitched notes; on-beat notes; distinct pitched onsets with two or more pitches (pairs); chord events;
  the MG-617 melody line's notes, intervals and leaps (|iv| > 4 for leap_recovery, |iv| >= 5 for interval.leap_ratio);
  two-bar phrase comparisons; onsets; bars; sections; tracks. Every other id gives null and `not_counted`.
- [ ] T005 [US1] Build the rows from `registryReport(c)`, in registry order:
  - value is null when unknown or eligible 0, and status follows;
  - legacy_value comes from MetricValue.value only for harmony.dissonance_rate, melody.leap_recovery, rhythm.accent_alignment
    and arrangement.role_separation when they are unknown;
  - definition and source come from `findMetricSpec(id)`;
  - melody metrics get melody_source {kind, tracks}.
- [ ] T006 [US1] Create tests/core_standalone/metric_detail_check.cpp and register it in tests/core/CMakeLists.txt (the
  mg_test_program pattern, lines 564-568, linking mg_core), with tests `backlog.mg3379.ac02`, `ac03`, `ac05` and `ac06`, and
  PASS_REGULAR_EXPRESSION "metric_detail_check: OK". Cases:
  - `ac03_empty` (CX015-0073): every counted row is unknown with eligible 0 and value null;
  - `ac02_reasons` (CX007-0042): repeated notes gives leap_recovery `no_leaps` with legacy_value 1.0 and value null. Silence, a
    polyphonic crossing and an unresolved ending each give the expected codes and counts;
  - `ac05_real_zero` (CX016-0075): a stepwise melody gives interval.leap_ratio 0 measured with eligible above 0, and
    leap_recovery unknown;
  - `ac06_no_lead` (CX016-0144): no lead track gives melody_source `fallback` with the track name, and the counts of melody
    notes, leaps and phrase comparisons;
  - `consistency`: over all fixtures and counted rows, eligible 0 implies unknown; measured implies eligible above 0; an absence
    code (`no_...`) implies eligible 0. Threshold codes (`melody_too_short`, `fewer_than_two_phrases`, `single_bar`,
    `fewer_than_three_sections`, `too_little_material`) may have eligible above 0. No `unlisted` code appears.

## Phase 4: User Story 2 - key evidence and defaulted inputs (P1)

- [ ] T007 [US2] In metric_detail.cpp, fill KeyEvidence from `estimateKeyWith(c, {mode = KeyMode::NotesOnly})`: defined,
  key, score, margin and reason (`empty`, `flat_distribution`). Fill `defaulted` from `!c.keyDeclared` and
  `!c.tempoDeclared` (score.h:131-132).
- [ ] T008 [US2] In metric_detail_check.cpp add, under `backlog.mg3379.ac01` and `ac08`:
  - `ac01_key` (CX005-0003): the empty song is undefined (`empty`); a 12-pitch-class equal song is undefined
    (`flat_distribution`); a C-major scale song is defined C major;
  - `ac08_defaulted` (CX016-0301): a song read from a MIDI file with no key or tempo event lists both as defaulted, and every
    row carries a definition and a source.

## Phase 5: User Story 3 - overlap without a reference (P2)

- [ ] T009 [US3] In src/analysis/originality_screen.cpp, when `sources.empty()`: `r["max_overlap"] = Json()` and
  `r["overlap"] = {status: "unknown", reason: "no_reference", eligible_sources: 0}`. Otherwise add `{status: "measured",
  reason: null, eligible_sources: sources.size()}`. Update the readers:
  - src/analysis/album/album_duplicates.cpp:116: a null value is "not measured", and that side is skipped, never 0;
  - src/cli/studio/studio_screen.cpp:190: `"max_overlap": {"type": ["number", "null"]}`, with `overlap` in properties;
  - src/mcp/tools/inspection_tools.cpp:641: add `overlap` to the screen properties.
- [ ] T010 [US3] Add `backlog.mg3379.ac04` (CX015-0122) to metric_detail_check.cpp: a screen with no reference gives
  not_screened, a null max_overlap and the unknown overlap block. With one identical reference it gives max_overlap 1.0 and a
  measured block with 1 source.

## Phase 6: CLI and polish

- [ ] T011 In src/cli/studio/studio_album_export.cpp `cmdMetrics` (717), add the boolean `detail`: refuse it with `seeds` as
  `studio.usage.detail`, otherwise add `j["detail"] = toJson(metricDetail(score))`. Add the parameter to the schema at about
  line 1480, and regenerate the command catalog and interface index.
- [ ] T012 Create tests/cli/studio/metrics/metric_detail_cli.cmake and register `cli.studio_metrics_detail` in
  tests/cli/CMakeLists.txt beside cli.metrics_batch (1552):
  - `studio metrics --mgl empty --detail --json` gives the empty rows;
  - `--detail --seeds 1,2` exits 2;
  - without `--detail`, the output bytes equal tests/cli/studio/metrics/fixtures/metrics_default.json, recorded from main
    before the change and committed with this task (the `default-bytes` fault);
  - two runs are byte-identical.

## Dependencies

T001 -> T002 -> T003..T005 -> T006; T007 -> T008; T009 -> T010 (independent of US1); T011 needs T005 and T007; T012 needs
T011.

## Splits

MG-3379b (counts for the other families, and `--seeds` detail), MG-3379c (album order and diversity unknown, CX016-0212),
MG-3379d (GUI metric panels, studio window slot).

## Rulings needed

`melody.phrase_development` unknown without a lead: a new `@2` metric, which needs a research or owner ruling (research R5).
