# Tasks: MG-2998 Metric coverage report

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/metrics-batch-coverage.md

**Tests**: required; feature regex `^backlog\.mg_2998\.ac01_(eligible_missing_condition|planted)$` (covers CX015-0220, CX015-0392, CX016-0280, CX017-0021); regression regex `^(cli\.metrics_batch|core\.metrics_batch_units|core\.r6_studio_catalog_|governance\.interface_index)`.

## Phase 1: Setup

- [x] T001 Declare in `include/midigenesis/analysis/metrics_batch.h`: `kMetricsBatchCoverageSchema = "mg.metrics_batch.coverage/1"`, `struct CoverageLine`, `metricsBatchCoverage`, `metricsBatchCoverageText`, `validateCoverage` (plan.md signatures)

## Phase 2: Foundational

- [x] T002 In `src/analysis/metrics_batch.cpp` implement `metricsBatchCoverage`: per registry metric i, a failed row (`!ok()`) counts not_scored; an ok row with `statuses[i] == "known"` counts eligible; any other status counts missing and its text is tallied; top_reason = highest tally, ties by the smaller text, "" and 0 when missing is 0; failure_condition = `metricRegistry()[i].unknownWhen` verbatim
- [x] T003 In `src/analysis/metrics_batch.cpp` implement `metricsBatchCoverageText` (lines `# mg.metrics_batch.coverage/1`, `# scorer_sha256 <hex>`, `# rows <n> <songs|windows>`, header `metric\teligible\tmissing\tnot_scored\tfailure_condition\ttop_reason\ttop_reason_count`, cells through `cell()`, '\n' line ends) and `validateCoverage` (a line per metric in registry order; "eligible + missing + not_scored = n"; counts equal a recount from the rows; failure_condition "non-empty" and equal to the registry's)

## Phase 3: User Story 1 - coverage report (P1)

**Independent test**: five rows (3 known, 1 unknown, 1 failed): harmony.chord_tone_duration 3/1/1, its condition "no chord map, or no pitched note overlaps a chord", reason x1; every metric sums to 5.

- [x] T004 [US1] In `src/cli/studio/studio_metrics_batch.cpp`: value option `coverage` (add to `row.valueOptions`, line 187); refuse an existing coverage file without `--overwrite` before scoring with `studio.output.exists` beside the `--out` check (line 94); after `inv.writeOutput` of the table, build the row pointers (normal rows, or every `PartRow::row` in part mode, unit `windows` when `--window-bars` is given, else `songs`), write `metricsBatchCoverageText` with `inv.writeOutput(..., "tsv")`, then set summary `coverage` and `coverage_schema`; nothing changes without the option
- [x] T005 [US1] Catalog in `metricsBatchCatalog()` (same file): `params.coverage` (string, 1..4096), optional output `coverage` and `coverage_schema` (enum the schema); one example with `--coverage`
- [x] T006 [US1] Add modes `coverage-units` and `coverage-planted` to `tests/cli/studio/metrics_batch/metrics_batch_check.cpp` (dispatch at line 424); coverage-units scores five entries with `scoreBatchEntry` (three songs written to the work folder with chord events, one without, one missing file) and checks the expected counts, condition, reason and sums; planted: four mutated reports (one sum off by one; eligible and missing swapped against the rows; a blank failure condition; a dropped line) each rejected, printing `metrics_batch_check: OK coverage-planted (4 rejected)`
- [x] T007 [US1] Register in `tests/core/CMakeLists.txt` after line 1779: `backlog.mg_2998.ac01_eligible_missing_condition` (`metrics_batch_check coverage-units`, PASS `metrics_batch_check: OK coverage-units`) and `backlog.mg_2998.ac01_planted` (PASS `metrics_batch_check: OK coverage-planted [(]4 rejected[)]`), TIMEOUT 300
- [x] T008 [US1] Case B10 in `tests/cli/studio/metrics_batch/metrics_batch_cli.cmake`: `--coverage` on the committed fixtures gives one line per registered metric whose counts match the table's status columns; an existing coverage file without `--overwrite` exits 7 and leaves both files absent or unchanged; a run without `--coverage` gives a table and summary byte-identical to the B2 run; time the run with and without on the fixture list (SC-003, under 5% extra, reported)

## Phase 4: Polish

- [X] T009 Regenerate `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, `parity-report.md`, `tests/cli/studio/parity/parity-map.json` and the interface index; run the feature and regression regexes (gate 4c review 2026-12-25: the generated command-catalog.md, cli-reference.md, parity-report.md and parity-map.json carry --coverage (MG-2998); governance.r6_cli_reference_deterministic, governance.r6_cli_reference_complete, governance.r6_cli_parity, governance.interface_index, backlog.mg_2998.ac01_eligible_missing_condition, backlog.mg_2998.ac01_planted and cli.metrics_batch passed in gate 4c test-product.log)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006, T007 after T003; T008 after T005; T009 last.

## Parallel

T006/T007 (tests) and T004/T005 (CLI) touch different files and can run in parallel after T003.

## Strategy and splits

One feature, about 2.5 h, no split. GUI coverage view: a separate studio window split.

## Phase 5: 59eda7c72e and research's sentences of 2026-12-26 (built 2026-12-31 on feat/night-group-4)

- [x] T010 Time of the report on 100 songs, under 5% of the batch (backlog.mg_2998.sc03_time; from 59eda7c72e, SC-003).
- [x] T011 The report with `--part drums --window-bars` (cli.metrics_batch B11; from 59eda7c72e).
- [x] T012 Neither file left when one can't be written, one file for both refused (cli.metrics_batch B11 and studio_metrics_batch.cpp; from
  59eda7c72e).
- [x] T013 [US1] Six songs with 0, 0, 1, 1, 2 and 3 eighth pairs and three songs with another reason: the six win, count 6, text of the 0
  (coverage-units in tests/cli/studio/metrics_batch/metrics_batch_check.cpp). Wrong program it catches: a tally by raw text (2, and the
  other reason would win).
- [x] T014 [US1] cli.metrics_batch B12: the report's table_sha256 is the table's, in song and window mode; the report of a second list beside
  the first table is refused by the same check. Wrong programs it catches: no line; the hash of something other than the file.
- [x] T015 [US1] The tally and the header line in src/analysis/metrics_batch.cpp, the caller in src/cli/studio/studio_metrics_batch.cpp.
- [x] T016 Run the feature and regression regexes in a build (feature regex now `^backlog\.mg_2998\.`). Way in: `studio metrics batch --coverage`.
  No golden changes; generated lists to renew: none (the catalogue text of `--coverage` stays).

- [x] T017 The report is taken back when the table's save fails, also after both places were found free (backlog.mg_2998.fr004_take_back,
  tests/cli/studio/metrics_batch/coverage_take_back_check.cpp). B11 of T012 is refused before anything is written, so it doesn't reach that
  line. Wrong programs it catches: no take-back; the table written first; a take-back that removes a report which replaced an older one. Written, not built.

- [x] T018 One file under two names is refused with isSameFile in src/cli/studio/studio_metrics_batch.cpp, asked before the check for inputs
  (backlog.mg_2998.fr004_one_file). Wrong programs it catches: the names compared as text (cov.tsv and COV.tsv on Windows: with --overwrite
  the table replaced the report); every pair that differs in case refused, also on a disk that tells them apart; the check asked
  after "already exists". Letter case counts for ASCII letters only, as everywhere in isSameFile. Written, not built.

T010 to T016 are in the code and were first run green in test-2.log; T017 and T018 are written and not built. No gate has run any of them
yet, and they stay open until an outside reader has read them.

First run 2026-12-31 (logs C:/GIT/MidiGenesis-tmp/group-logs/g4p1/): test-1.log showed two red lines of B11: the test's own file names existed from an earlier step. Fixed in the test; test-2.log green.
