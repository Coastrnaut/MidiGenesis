# Feature Specification: MG-2998 Metric report: eligible, missing and failure condition per metric

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2998-mg-2998-cap-evaluation-metrics-metric-report-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2998: each metric shows its eligible count, missing count and failure condition (four identical asks CX015-0220, CX015-0392, CX016-0280, CX017-0021); planted runs must be rejected. Values, table and registry unchanged."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: How is the coverage report asked for? → A: An opt-in `--coverage FILE` on `studio metrics batch`; the report is a tab-separated file (schema line `# mg.metrics_batch.coverage/1`, then a header), and only then does the summary gain `coverage` (the written path) and `coverage_schema`.
- Q: When is a song "not scored" for a metric? → A: When its row failed (unreadable, unparsable or a bad lead track), so every metric of that row counts it as not scored; missing counts only scored rows whose metric is unknown.
- Q: How are drum-part window rows counted? → A: Each row of the table (a song or a window) counts once; the header names the unit (`songs` or `windows`).

### Session 2026-12-23

- Q: Is the sum rule a requirement? → A: Yes: for every metric, eligible + missing + not scored MUST equal the table's row count (FR-003); repair from the independent reader (reader acac, 2026-12-23, coverage.md CHK002).

### Session 2026-12-31

Research's sentences of 2026-12-26 (group QUY) are taken over into FR-002 and FR-004.

- Q: What is a number inside a reason? → A: digits, with a decimal part if there is one. "0 eighth pair(s), at least 4 needed" and
  "3 eighth pair(s), at least 4 needed" are one reason.
- Q: Does the schema get a new number for the new header line? → A: no, it stays `mg.metrics_batch.coverage/1`: the feature isn't recorded
  yet and no reader of the file exists.
- Q: How does a person check that a report and a table belong together? → A: by the SHA-256 of the table file, with any program that
  computes one; the summary of the run names it too (`out.sha256`).
- Q: And letter case, or `--coverage` against `--list` and the maps? → A: letter case, `--coverage` against `--out`, against the list and
  against the songs is done here (FR-004). Letter case counts for ASCII letters only, as everywhere in the product. The maps
  stay on MG-4870's list.

## User Scenarios & Testing *(mandatory)*

When many songs are scored at once, the table shows a value or a reason per song and metric, but nobody can see per metric
how many songs it could score, how many it could not, and under what condition it fails. A researcher reading a corpus
summary needs that to know whether a metric's statistics rest on 900 songs or 12.

### User Story 1 - A per-metric coverage report for a batch (Priority: P1)

The person scores a list of songs and asks for a coverage report. For every registered metric the report gives: the
eligible count (songs where the metric has a value), the missing count (songs scored where the metric is unknown), the
not-scored count (songs that could not be read or parsed), the failure condition (the metric's documented condition for
unknown) and the most frequent reason seen with its count.

**Why this priority**: all four asks (CX015-0220, CX015-0392, CX016-0280, CX017-0021) are this one statement.

**Independent Test**: a list of 5 songs (3 with chord events, 1 without, 1 unreadable): harmony.chord_tone_duration shows eligible 3, missing 1, not scored 1, its failure condition "no chord map, or no pitched note overlaps a chord", and the reason seen once.

**Acceptance Scenarios**:

1. **Given** a batch with a coverage report requested, **When** the batch has run, **Then** every registered metric has one line with eligible, missing, not scored, failure condition and top reason, and eligible + missing + not scored = the table's rows.
2. **Given** a planted report (counts changed so they do not add up or disagree with the table, a failure condition blanked or a metric line dropped), **When** the test checks it, **Then** the test rejects it.
3. **Given** no coverage report requested, **When** the batch has run, **Then** the table and summary are byte-identical to today's.
4. **Given** nine songs of which six miss a metric for reasons that differ only in a number ("0 eighth pair(s), at least 4 needed" up to
   "3 eighth pair(s), at least 4 needed") and three for one other reason, **When** the report is made, **Then** the six win: the top reason
   is the text with 0 and its count is 6 (backlog.mg_2998.ac01_eligible_missing_condition).
5. **Given** two batches, each with a table and a report, **When** the SHA-256 of a table file is compared with the line `# table_sha256`
   of a report, **Then** it is equal for the table and the report of one run, and different across the two runs (cli.metrics_batch).
6. **Given** `--coverage` and `--out` that name one file (the same name, "./" before it, another letter case where the disk ignores it, a
   link), with or without `--overwrite`, **When** the batch is started, **Then** it is refused with exit code 2 and no file comes, goes or
   changes. **Given** `--coverage` on the list or on a song that is read, **When** the batch is started, **Then** it is refused too, and
   both keep their bytes (backlog.mg_2998.fr004_one_file).
7. **Given** a table and its scorer digest, **When** the report is made, **Then** its head names that digest, the table's row count and the
   unit: `songs`, or `windows` when `--window-bars` is given (backlog.mg_2998.ac01_eligible_missing_condition; cli.metrics_batch for
   windows).

### Edge Cases

- An empty list is refused as today (no report written).
- A coverage report path that exists without overwrite is refused before scoring, as for the table.
- Drum-part mode: one line per metric counted over the rows of the table, which are songs, or windows when `--window-bars` is given;
  eligible + missing + not scored = rows, and the header names the unit.
- A metric known in every song: missing 0, top reason empty.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The batch scoring MUST accept an opt-in coverage report output.
- **FR-002**: The report MUST hold one line per registered metric in registry order: metric id, eligible, missing, not scored, failure condition (verbatim) and most frequent unknown reason with its count. Reasons that differ only
  in their numbers count as one reason. The report shows its smallest text and the count of the whole group; ties between groups go to
  the smaller text.
- **FR-003**: Counts MUST be derived from the same rows as the table, so they agree with the table's status columns. For every metric, eligible + missing + not scored MUST equal the table's row count.
- **FR-004**: The report carries the table's scorer digest, the row count, the unit and `# table_sha256 <hex>`, the SHA-256 of the exact table
  bytes of the same run. A report whose table_sha256 differs from the table beside it belongs to another run.
  `--coverage` and `--out` that are one file, also by another letter case where the disk ignores it, by "./" or by a link, are refused
  before anything is written; so is a report over the list or over a song that the command reads.
- **FR-005**: Without the request, every output stays byte-identical; no metric value, registry row, CHART input or stored song changes; offline.

### Key Entities

- **Coverage line**: metric, eligible, missing, not_scored, failure_condition, top_reason, top_reason_count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the five-song fixture the report's counts and condition match the expected values for every metric checked, and sums equal 5 for all metrics (backlog.mg_2998.ac01_eligible_missing_condition).
- **SC-002**: Four planted reports (a sum off by one, a count disagreeing with the table, a blank failure condition, a dropped metric line) are each rejected (backlog.mg_2998.ac01_planted).
- **SC-004**: Reasons that differ only in a number count as one (6 of 9 songs, the text with 0; backlog.mg_2998.ac01_eligible_missing_condition).
  The report's `# table_sha256` equals the table of its own run and differs from that of another run (cli.metrics_batch). One file for
  both outputs under each of the four spellings, or a report over an input, is refused with every file unchanged (backlog.mg_2998.fr004_one_file).
- **SC-003**: The coverage report adds under 5% to the batch run time on 100 songs.

## Assumptions

- The four asks are identical; one test covers all four ids.
- "Failure condition" is the metric's recorded unknown condition; it is shown, not rewritten.

## Notes

- **GUI split (studio window slot)**: a coverage view in the studio's metric screens is a separate split.
