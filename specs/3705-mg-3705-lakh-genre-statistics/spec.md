# Feature Specification: Per-genre and all-genre metric statistics from the Lakh scores

**Feature Branch**: `feat/mg-3705-lakh-genre-statistics` (spec folder `specs/3705-mg-3705-lakh-genre-statistics`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger MG-3705 (owner amendment 2026-12-18, CLAUDE.md "Lakh MIDI Dataset ... scored offline to derive metric
statistics"). Scope: "Join Lakh scores to genre tags (Lakh-MSD match plus tag source research approves); compute
per-genre and all-genre percentile ranges (P5/P25/P50/P75/P95) per metric with counts; aggregate statistics only".
Acceptance:
- AC-1: a versioned statistics file (aggregate only, with attribution and genre counts) is committed;
- AC-2: genres below a minimum count are flagged thin;
- AC-3: a recompute is byte-identical;
- AC-4: no per-song data.

**Rules source (pinned)**: research's frozen rules file `research-lakh.md` (quality-metrics dialogue, kept outside the
repository in MidiGenesis-tmp/steer-dialogue/quality-metrics), sha256
`4478ee85f546857cac1aff453ad07ec7f602c4f42c8c50c44d925c0f412d1c91`, sections 1, 2, 7 and 8 (corpus, genre, observed
counts, mismatch exclusion). Sections 1-9 are frozen; a later change arrives only as a dated amendment section of that
file, and this feature follows an amendment only through a new spec amendment (`amendments/NNN.md`) that names the new
file hash. Research owns the genre tag choice (ledger note).

**Wording note (2026-12-18, rules amendment 1)**: research confirmed the four defaults of the Clarifications below as
section 10 of research-lakh.md (Last.fm sets under 100 files: n and label counts only; 100-199 files: smallest tier set
reaching 100; CIs: 2,000 artist-key cluster resamples with a recorded seed, files resampled only where there is no
artist; Last.fm: a TSV export kept in MidiGenesis-tmp/lakh, its sha256 and exact command recorded beside the result).
Sections 1-9 are unchanged and the 4478ee85 pin stands for them; the file with section 10 appended has sha256
`6acc66cb…`; FR-002 checks the frozen part (sections 1-9), so later amendments (sections 11-13 by 2026-12-18) need no
new pin. S1264 is verified by research (research only, strictly
non-commercial). No FR or SC id changes.

**Wording note (2026-12-18, MG-3706 hand-off)**: checked against MG-3706's FR-002 and data model
(feat/mg-3706-3707-cross-genre-chart e416924d0). The fields MG-3706 consumes are added under its names: per genre
`eligible`, `tier`, `quantile_rule`, `computed_utc`, `lead_median_pitch_p50`, `spearman`; per rotation `rotation`,
`held_out_fold`, `fit_folds`, `n_fit`; per metric `n_known`, `unknown_share`, `p5`..`p95`, `p5_ci`..`p95_ci`,
`mode_share`, `lead_rule` (FR-016, FR-018, FR-021, FR-026..FR-028). All five rotations carry fit quantiles and held-out
counts for MG-3707's coverage report; MG-3707 computes the joint "inside every chosen bound" share from the per-file
tables in MidiGenesis-tmp using these per-rotation bounds, because the chosen terms are not known here.

**Amendment 001 (2026-12-18, research-lakh.md amendments 10-18, pin `0a62bada…eb26f28be`)**: one combined Lakh +
GigaMIDI corpus, levels A/B/C, artist groups, per-source rotation 0 block; see `amendments/001.md`, which replaces the
parts of this spec it names. **Amendment 002** (research-lakh.md amendment 19, pin `c9cba21e…edc3209f4a`): a genre
whose top 3 artist groups hold more than one third of its files is descriptive only; see `amendments/002.md`.

**Predecessor**: MG-3704 (`mg_evidence lakh-select` applies the corpus rules of sections 1 and 8 and writes corpus.tsv
and selection.json; MG-3703 `studio metrics batch` scores corpus.tsv into the stage 1 table and rest.tsv into the
optional stage 2 table). **Consumer**: MG-3706 (the
cross-genre CHART profile), which owns the metric screen of rules section 3 and the profile form of section 4.

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is a reversible lead default (CLAUDE.md), reported to research in the next summary.

- Q: Where do the artist key and the fold come from? → A (research condition, relayed by the lead 2026-12-18): from
  MG-3704's corpus.tsv (`lakh-select`), which writes the C++ casefolded artist key and the fold per kept file. MG-3705
  reads both columns and never recomputes them, so one artist key is used everywhere (T3, folds, cluster bootstrap).
  Research's planning counts (rules 7 and 8) are not binding.
- Q: Does MG-3705 apply the corpus rules (match cut, mismatch exclusion, one file per track, validity filters)? → A: No.
  MG-3704's `lakh-select` applies them; MG-3705 takes corpus.tsv as the kept set and copies selection.json's step and
  drop counts into the output unchanged.
- Q: Which tier set does a genre that never reaches 200 files use for its descriptive quantiles? → A: The smallest of
  T1, T1+T2, T1+T2+T3 that reaches 100 files (least pooling, the same principle as the profile tier); n is reported for
  every tier set of every genre.
- Q: Do the Last.fm funk and industrial sets get quantiles when they hold fewer than 100 files (rules 7 says "n and
  descriptive quantiles", rules 2.3 and 2.5 say the n rule applies)? → A: The n rule applies: below 100 files, n and the
  label distribution only. The wording difference is reported to research; a research amendment can lift it.
- Q: How is the bootstrap CI computed? → A: 95% percentile interval, 2,000 resamples of artist keys (cluster bootstrap,
  all files of a drawn artist taken together), seed = the first 8 bytes (big-endian) of sha256("3705:" + population
  name + "|" + metric id), using the core's existing seeded bootstrap engine.
- Q: How are numbers written so a recompute is byte-identical? → A: Canonical JSON (sorted keys, two-space indent, LF,
  final newline); every statistic rounded half-away-from-zero to 6 decimal places and written in fixed notation with
  trailing zeros removed; counts as integers; a missing statistic as `null`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Per-genre ranges for the cross-genre profile (Priority: P1)

The engineering lead (for MG-3706) and research need, for each CD2C genre, the human-transcription range of every
metric: P5, P25, P50, P75 and P95, with the number of files and of unknown values, the label tier used and whether the
genre is large enough for a profile. They run one offline command over the MG-3704 score table and the label files in
MidiGenesis-tmp, and commit the one statistics file it writes.

**Why this priority**: MG-3706 cannot fit one-sided bounds without these ranges and their tiers; the owner wants
MG-3703..3707 done as soon as possible.

**Independent Test**: Run the command on the synthetic in-repo fixture (generated labels, folds and scores) and check
every genre's status, tier, counts and quantiles against hand-computed values.

**Acceptance Scenarios**:

1. **Given** a genre with at least 200 corpus files in T1, **When** the command runs, **Then** the genre
   is `profile` with tier `T1`, has whole-genre quantiles, five per-fold quantile rows (each fitted on the other four
   folds) and bootstrap CIs, and is not flagged thin.
2. **Given** a genre with fewer than 200 files in T1 but at least 200 in T1+T2, **When** the command runs, **Then** its
   tier is `T1+T2` and the T1-only quantiles are reported beside it because T1 has at least 100 files.
3. **Given** a genre whose largest tier set has 100-199 files, **When** the command runs, **Then** it is `descriptive`
   (quantiles with bootstrap CIs, no fold rows) and flagged thin.
4. **Given** a genre whose largest tier set has fewer than 100 files, **When** the command runs, **Then** it is
   `count_only`: n per tier set only, no quantile, and flagged thin.

---

### User Story 2 - All-genre statistics and corpus accounting (Priority: P1)

Research needs the "all Lakh" ranges (every file that survives the corpus rules, labelled or not) and an exact account
of how many files each rule removed, so the paper can state n, filters and licences.

**Why this priority**: The all-genre range is the fallback for genres without a profile, and the drop counts are the
evidence that the frozen rules were applied.

**Independent Test**: On the synthetic fixture (a generated corpus.tsv, selection.json and stage 1 table), the output's
selection counts equal selection.json's, the all-genre n equals the corpus rows whose table row is `ok`, and failed
rows are counted, not used.

**Acceptance Scenarios**:

1. **Given** selection.json, **When** the command runs, **Then** its step and drop counts appear unchanged in the
   output's `selection` block.
2. **Given** a corpus row whose stage 1 table row has a `row_status` other than `ok`, **When** the command runs,
   **Then** the file is excluded from every population and counted under `score_failed`.
3. **Given** the optional stage 2 table, **When** the command runs, **Then** its statistics appear only in a separate
   `all_lakh_full` block (stage 1 and stage 2 `ok` rows, no filter, no genre), never mixed with the matched corpus.

---

### User Story 3 - Funk and industrial descriptive sets (Priority: P2)

Research compares the funk and industrial charts with the closest human sets. The Last.fm tag rule (rules 2.5) picks
funk-tagged and industrial-tagged tracks; these sets are descriptive only and never get a profile.

**Why this priority**: Useful for the paper's mismatch statement (Funk and Industrial are not CD2C labels), but MG-3706
does not depend on it.

**Independent Test**: On the synthetic fixture, a track tagged both funk and industrial is in neither set; a track whose
funk tag is the 4th strongest is not in the funk set; the CD2C label distribution of each set is reported.

**Acceptance Scenarios**:

1. **Given** the Last.fm tag export, **When** the command runs, **Then** each set reports n, its CD2C/tier label
   distribution and, only if n >= 100, descriptive quantiles with CIs; the block is marked "research statistics only,
   strictly non-commercial (S1264)".

---

### User Story 4 - Byte-identical recompute without per-song data (Priority: P1)

Anyone with the same inputs recomputes the file and gets the same bytes. The file and the repository never hold a song,
file name, MD5, MSD track id, artist name or any per-file row.

**Why this priority**: AC-3 and AC-4 and the owner amendment (statistics only; files stay in MidiGenesis-tmp).

**Independent Test**: Run twice on the synthetic fixture and compare bytes; scan the output for every identifier present
in the synthetic inputs.

**Acceptance Scenarios**:

1. **Given** the same inputs, **When** the command runs twice, **Then** the outputs are byte-identical.
2. **Given** the synthetic inputs, **When** the output is scanned for each input MD5, track id, artist name and file
   path, **Then** none occurs.

### Edge Cases

- A required input is missing, unreadable or lacks a required column: the command refuses with a named error and writes
  nothing (no partial file).
- A metric is unknown for every file of a genre: its quantiles are written as `null` with the unknown count; the genre
  status still follows the file count.
- A metric has fewer than 2 known values in any population (genre, T1-only, all-genre, Last.fm set or fold-fit set):
  its quantiles and CIs are `null` for that population, with n known and n unknown still given.
- A corpus row without a stage 1 table row, or a table row whose `file` is not in corpus.tsv: the command refuses
  (`lakh.join`), because the two files come from one MG-3704 run.
- Different artists who share a name share one key (rules 2.4); the track list carries no artist id, so the command
  reports, as the available proxy, the number of artist keys whose T1/T2-labelled tracks carry more than one label.
- The score table holds metric columns not in the registry: they are reported as they are (MG-3706 screens).
- The observed counts differ from research's planning counts (rules 7 and 8) or a genre's tier differs from the lead's
  expectation (Rock, Pop, Country T1; Electronic, RnB T1+T2; Metal descriptive): the file reports what the rules give;
  the difference is reported to research, never "fixed" by changing a rule.

## Requirements *(mandatory)*

### Functional Requirements

**Inputs and boundaries**

- **FR-001**: The feature MUST provide one offline command, `mg_evidence lakh-stats`, that reads only explicitly named
  input files: MG-3704's corpus.tsv and selection.json, the stage 1 score table, optionally the stage 2 score table, the
  tagtraum CD2C and CD2 label files, optionally a Last.fm tag export, and the pinned rules file. It MUST make no network
  connection and download nothing.
- **FR-002**: The command MUST record the sha256 of every input file (never its path) and refuse to run when the rules
  file's frozen part does not hash to the pinned value `4478ee85…0c412d1c91`. The frozen part is the whole file when
  it has no amendment, otherwise the bytes before the blank line that precedes the `## 10.` heading (sections 1-9,
  ending with their final line break); amendments (sections 10 onward) may grow without changing the pin. Both the
  whole-file and the frozen-part sha256 are recorded.
- **FR-003**: The build, the tests and the gates MUST never read the Lakh dataset or any file in MidiGenesis-tmp; the
  in-repo tests MUST use synthetic inputs only.
- **FR-004**: No metric value MUST change: the command reads the score table's values and never recomputes or edits a
  metric.

**Corpus (rules sections 1 and 8, applied by MG-3704)**

- **FR-005**: The kept set MUST be exactly the rows of corpus.tsv; the command MUST NOT re-apply or alter any corpus
  rule (match cut, mismatch exclusion, one file per track, validity filters).
- **FR-006**: The artist key and the fold of each file MUST be read from corpus.tsv and never recomputed; they are used
  for T3, for the fold rows and for the cluster bootstrap.
- **FR-007**: The command MUST join corpus.tsv to the stage 1 table on the file entry (corpus path = table `file`) and
  refuse (`lakh.join`) unless both hold the same set of files with no path repeated in either.
- **FR-008**: A file whose table `row_status` is not `ok` MUST be excluded from every population and counted under
  `score_failed`.
- **FR-009**: The `selection` block of the output MUST copy selection.json's step and drop counts unchanged, with its
  sha256; MG-3705 adds only `score_failed` and the label counts.
- **FR-010**: The command MUST refuse (`lakh.scorer`) a table whose `scorer_sha256` differs between rows (or between the stage 1 and stage 2
  tables), and record the
  scorer sha256 in the output.

**Labels and tiers (rules 2.1-2.4)**

- **FR-011**: T1 MUST be the CD2C label of the track; T2, for a track without T1, its CD2 majority label (field 2),
  with tracks that also carry a minority label (field 3) kept in T2 and counted; T3, for a track without T1 or T2, its
  artist's label when that artist key has at least 3 tracks labelled in T1 or T2 and one label holds at least 70% of
  them. The artist's labelled tracks are counted over the corpus.tsv files (the only files that carry the shared
  artist key); research's planning counts are not binding.
- **FR-012**: The genre list MUST be read from the CD2C file itself and written with the file's sha256; no label is
  assumed.
- **FR-013**: For each genre the profile tier MUST be the smallest of T1, T1+T2, T1+T2+T3 that reaches 200 kept files.
  A genre that reaches 200 is `profile`; one whose largest tier set has 100-199 files is `descriptive` and uses the
  smallest tier set that reaches 100; one with fewer than 100 is `count_only`. Every genre reports n for each of the
  three tier sets. Tiers are never pooled silently: every genre block names its tier set.
- **FR-014**: A genre whose status is not `profile` MUST carry `thin: true`; a `profile` genre carries `thin: false`.
- **FR-015**: For a `profile` or `descriptive` genre whose chosen tier set is wider than T1, the T1-only quantiles MUST
  be reported beside it when T1 has at least 100 files.

**Statistics**

- **FR-016**: For every metric column, every population of at least 100 files MUST give `n_known`, `n_unknown`,
  `unknown_share` (n_unknown / n), `mode_share` (the largest share of known values equal to one value) and `p5`, `p25`,
  `p50`, `p75`, `p95` over the known values (quantile type 7, `quantile_rule: "hyndman_fan_7"`); smaller populations give
  counts only (FR-022).
- **FR-017**: Every population that reports quantiles (genres, T1-only, all-genre, Last.fm sets, fold-fit sets) MUST give a 95% bootstrap CI for each of the five quantiles,
  as a percentile interval over 2,000 resamples of artist keys (cluster bootstrap), seeded with the first 8 bytes of
  sha256("3705:" + population name + "|" + metric id), so the result is deterministic. The intervals are written as
  `p5_ci`, `p25_ci`, `p50_ci`, `p75_ci`, `p95_ci` ([low, high]).
- **FR-018**: A `profile` genre (`eligible: true`) MUST give five rotations: rotation r holds out fold r and fits on the
  other four (`rotation`, `held_out_fold`, `fit_folds`, `n_fit`), with the FR-016 fields and CIs of FR-017 on the fit
  set, the held-out n of fold r, and per metric the number of held-out known values below the fitted
  P5 and above the fitted P95 (the aggregate held-out coverage of rules section 5). A fold whose fit set holds fewer
  than 100 files carries counts only and `fit_too_small: true` (FR-022).
- **FR-019**: The all-genre block MUST cover every kept file, labelled or not, with the same statistics as a `profile`
  genre except fold rows (n known/unknown, quantiles, CIs), plus counts of files per tier and unlabelled. The optional
  `all_lakh_full` block covers the `ok` rows of the stage 1 and stage 2 tables with no filter and no genre; stage 2
  files have no artist key, so its CIs resample files (marked `bootstrap_unit: file`).
- **FR-020**: When the Last.fm export is given, the funk set {"funk", "p-funk"} and the industrial set {"industrial",
  "industrial metal", "industrial rock"} MUST be built by exact match after ASCII lowercasing of the tag with the scale-free rule (tag value >=
  0.5 x the track's strongest tag value, tag in the track's top 3 by value, at least 3 tags), excluding tracks in both
  sets; each set reports n, its T1/T2/T3 label distribution and, only when n >= 100, descriptive quantiles with CIs.
  The block MUST be marked "research statistics only, strictly non-commercial (S1264)" and MUST never carry a profile status.

**Output**

- **FR-021**: The command MUST write one versioned file, `resources/analysis/statistics/genre-statistics.json`,
  with a schema id and version, the interpretation sentence "Distributions of MIDI metrics over human-written Lakh
  transcriptions matched to the MSD. Not a quality measure.", the rules-file sha256, every input sha256, the scorer sha from the score table, the
  attribution block (S1261 Lakh MIDI Dataset, CC-BY 4.0, Raffel 2016; S1262 Million Song Dataset, Bertin-Mahieux et al.
  2011; S1263 tagtraum genre annotations, Schreiber 2015, research-only and non-commercial; S1264 Last.fm dataset for
  the MSD, research only, strictly non-commercial, citing Bertin-Mahieux et al. 2011 and the Last.fm dataset web
  resource; verified by research 2026-12-18), the selection block, the per-tier counts, the shared-name proxy count, and the genre,
  all-genre, `all_lakh_full` (when given) and Last.fm blocks.
- **FR-022**: The output, stdout and every error message MUST contain no per-file row, file name, path, MD5, MSD track
  id, song id, title, artist name or artist key, and the output no statistic over fewer than 100 files other than
  counts; an error names only the argument that failed.
- **FR-023**: The output MUST be byte-identical for identical inputs: canonical JSON in the evidence tool's pretty form
  (sorted keys, two-space indent, LF, final newline), statistics rounded half-away-from-zero to 6 decimal places and
  written as the shortest repr of the rounded value (`-0` as `0`), counts as integers, missing statistics as `null`, no clock reading (`computed_utc` is an argument, FR-028) and no
  host data.
- **FR-024** (amendment 001, research section 26): the statistics file has no version suffix
  (`genre-statistics.json`); each recorded run keeps its own sha256, and a later run replaces the file only through a
  new recorded run (old records keep the sha256 they were measured against).
- **FR-025**: The command MUST refuse, with a named error, the exit code of contracts/lakh-stats-command.md and no
  output file, when an argument (including `--computed-utc` in ISO-8601 UTC form) is missing or malformed (`lakh.usage`), an input is unreadable (`lakh.io`), the rules hash is wrong
  (`lakh.rules`), a required column or schema is absent (`lakh.columns`), the join fails (`lakh.join`), the scorer sha
  differs (`lakh.scorer`), a fold is outside 0..4, an artist key is empty or one artist key has two folds (`lakh.fold`),
  or the output path exists without `--replace` (`lakh.output_exists`).
- **FR-026**: For each `profile` genre the command MUST write `spearman`: for every pair of metric columns (key
  "a|b", a < b in byte order), Spearman's rho (average ranks for ties) over the rotation 0 fit files where both values
  are known; `null` when fewer than 100 such files or either side is constant.
- **FR-027**: Per genre, `lead_median_pitch_p50` MUST be the P50 (type 7) over the rotation 0 fit files of corpus.tsv's
  optional `lead_median_pitch` column (the median MIDI pitch of the lead lane under MG-3706's declared MIDI lead rule,
  written by MG-3704); `null` when the column is absent or fewer than 100 values are known. Per metric, `lead_rule` MUST
  be the name given by `--lead-rule` (the lead rule used when the stage 1 table was scored), or `null` when not given;
  MG-3706 decides which metrics depend on the lead lane.
- **FR-028**: `computed_utc` MUST be the ISO-8601 UTC value given by the required `--computed-utc` argument (the time of
  the run of record), so the output holds no clock reading and stays byte-identical for identical inputs and
  arguments (FR-023).

### Key Entities

- **Corpus row** (input, MG-3704 corpus.tsv, MidiGenesis-tmp only): one kept file's path, MD5, MSD track id, match
  score, artist key and fold.
- **Score table row** (input, MG-3703 format, MidiGenesis-tmp only): the file entry, row status, scorer sha256 and its
  metric values (empty = unknown).
- **Kept file** (in memory only): a corpus row joined with its `ok` table row and its T1/T2/T3 labels.
- **Population**: a set of kept files (a genre at a tier set, all genres, a Last.fm set, a fold-fit set) and its per-metric
  statistics.
- **Genre block**: genre, status (`profile`, `descriptive`, `count_only`), `eligible`, thin flag, tier set, n per tier,
  statistics, rotations, Spearman matrix, lead median-pitch P50 and the T1-only statistics where FR-015 applies.
- **Statistics file**: the one committed aggregate JSON file of FR-021.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: One statistics file is committed whose every CD2C genre has a status, a tier set (null for `count_only`), counts and a thin flag,
  and whose every `profile` or `descriptive` genre has the five quantiles per metric (AC-1, AC-2).
- **SC-002**: Two runs on the same inputs give byte-identical files, both on the synthetic fixture (test) and on the
  real inputs (recorded sha256 of both runs) (AC-3).
- **SC-003**: A scan of the committed file and the branch diff finds 0 MD5s, MSD track ids, song ids, file paths or
  artist names from the inputs (AC-4).
- **SC-004**: On the synthetic fixture, 100% of planted cases (each tier, the T3 3-track and 70% thresholds, each status
  boundary at 99, 100, 199 and 200 files, failed score rows, the join refusal, the Last.fm conflict and top-3 rules)
  give the hand-computed result.
- **SC-005**: The run on the real inputs reports, for each genre, the observed tier beside the lead's expected tier
  (Rock, Pop, Country T1; Electronic, RnB T1+T2; Metal descriptive) and every difference is sent to research.
- **SC-007**: For every eligible genre, every field of MG-3706's FR-002 (data-model "Genre statistics") is present
  under MG-3706's name, and all five rotations carry fit quantiles and held-out counts; the synthetic rules test checks
  the field list.
- **SC-006**: The metric values in the score table are unchanged by the run (the input sha256 before and after is
  equal), and no metric code changes in the diff.

## Assumptions

- MG-3704 delivers corpus.tsv with an `artist_key` column beside path, MD5, track, score and fold (research's condition,
  relayed by the lead), selection.json (`mg.lakh.selection.v1`) and the MG-3703 tables, as fixed in
  contracts/lakh-score-table.md. A difference in MG-3704's final column names is absorbed by a wording note, not a
  behaviour change.
- The dataset and label files are in MidiGenesis-tmp as downloaded on the owner's instruction; the command takes their
  paths as arguments.
- The Last.fm tag database is SQLite; the product has no SQLite library outside the Qt workspace, so the command reads a
  tab-separated export (track id, tag, value) made once with the `sqlite3` command-line program; the export command is in
  quickstart.md and the export's sha256 is recorded.
- The sources S1261-S1264 are registered on research/paper (01e13b0f3); this feature cites them and adds no source
  register entry.
- The metric screen (rules section 3) and the bounds (section 4) belong to MG-3706; this file reports every metric
  column.
