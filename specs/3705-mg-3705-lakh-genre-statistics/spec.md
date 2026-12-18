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

**Predecessor**: MG-3704 (the Lakh score table; it uses MG-3703 `studio metrics batch`). **Consumer**: MG-3706 (the
cross-genre CHART profile), which owns the metric screen of rules section 3 and the profile form of section 4.

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is a reversible lead default (CLAUDE.md), reported to research in the next summary.

- Q: How is the artist name casefolded for the artist key, given that the rules name Python-style casefolding and the
  tool is C++? → A: Surrounding spaces stripped, ASCII letters lowercased, every other byte kept. The number of artist
  keys that contain non-ASCII bytes is reported, so research can see how many keys could fold differently.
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

1. **Given** a genre with at least 200 files in T1 after the corpus rules, **When** the command runs, **Then** the genre
   is `profile` with tier `T1`, has whole-genre quantiles, five per-fold quantile rows (each fitted on the other four
   folds) and bootstrap CIs, and is not flagged thin.
2. **Given** a genre with fewer than 200 files in T1 but at least 200 in T1+T2, **When** the command runs, **Then** its
   tier is `T1+T2` and the T1-only quantiles are reported beside it because T1 has at least 100 files.
3. **Given** a genre whose largest tier set has 100-199 files, **When** the command runs, **Then** it is `descriptive`
   (quantiles with bootstrap CIs, no fold rows) and flagged thin.
4. **Given** a genre whose largest tier set has fewer than 100 files, **When** the command runs, **Then** it is
   `count_only`: n and the drop counts only, no quantile, and flagged thin.

---

### User Story 2 - All-genre statistics and corpus accounting (Priority: P1)

Research needs the "all Lakh" ranges (every file that survives the corpus rules, labelled or not) and an exact account
of how many files each rule removed, so the paper can state n, filters and licences.

**Why this priority**: The all-genre range is the fallback for genres without a profile, and the drop counts are the
evidence that the frozen rules were applied.

**Independent Test**: On the synthetic fixture, every planted drop reason (low match score, duplicate per MSD track,
mismatch list, duration, track count, drum track, metre) is counted exactly once, and the all-genre n equals the input
count minus the drops.

**Acceptance Scenarios**:

1. **Given** files that match the same MSD track, **When** the command runs, **Then** only the highest-scoring one is
   kept (ties: the smallest MD5) and the others are counted under `duplicate_track`.
2. **Given** a file whose MSD track is on the mismatch list, **When** the command runs, **Then** it is excluded from
   every tier, from the Last.fm sets and from the all-genre statistics, and counted under `msd_mismatch`.
3. **Given** the optional LMD-full score table, **When** the command runs, **Then** its statistics appear only in a
   separate `all_lakh_full` block marked "no genre", never mixed with the matched corpus.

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
   licence unverified (S1264)".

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
- A metric has fewer than 2 known values in a fold-fit set: that fold row is `null` for the metric.
- A file maps to several MSD tracks with equal best score: it is assigned to the smallest track id.
- An artist name shared by different artists: they share one key (rules 2.4); the number of artist keys carrying more
  than one MSD artist name spelling cannot be measured from the track list, so the command reports the number of keys
  that hold tracks under more than one CD2C label instead, as the proxy research asked for.
- An artist name with non-ASCII letters: the artist key lowercases ASCII letters only; the count of keys with non-ASCII
  bytes is reported (see Clarifications).
- The score table holds metric columns not in the registry: they are reported as they are (MG-3706 screens).
- The observed counts differ from research's planning counts (rules 7 and 8) or a genre's tier differs from the lead's
  expectation (Rock, Pop, Country T1; Electronic, RnB T1+T2; Metal descriptive): the file reports what the rules give;
  the difference is reported to research, never "fixed" by changing a rule.

## Requirements *(mandatory)*

### Functional Requirements

**Inputs and boundaries**

- **FR-001**: The feature MUST provide one offline command, `mg_evidence lakh-stats`, that reads only explicitly named
  input files: the MG-3704 matched score table, optionally the MG-3704 LMD-full score table, the Lakh match scores, the
  MSD track list, the tagtraum CD2C and CD2 label files, the MSD mismatch list, optionally a Last.fm tag export, and the
  pinned rules file. It MUST make no network connection and download nothing.
- **FR-002**: The command MUST record the sha256 of every input file (never its path) and refuse to run when the rules
  file's sha256 is not the pinned value `4478ee85…0c412d1c91` or a value named in a spec amendment.
- **FR-003**: The build, the tests and the gates MUST never read the Lakh dataset or any file in MidiGenesis-tmp; the
  in-repo tests MUST use synthetic inputs only.
- **FR-004**: No metric value MUST change: the command reads the score table's values and never recomputes or edits a
  metric.

**Corpus rules (rules section 1 and 8)**

- **FR-005**: A file MUST be kept only if its best match score is at least 0.5; each file is assigned to its single
  best-scoring MSD track (ties: smallest track id).
- **FR-006**: Where several kept files map to one MSD track, only the one with the highest score MUST be kept (ties:
  smallest MD5).
- **FR-007**: A file MUST be dropped if its MSD track is on the mismatch list (rules 8), from every tier, set and
  statistic.
- **FR-008**: A file MUST be dropped unless it parsed, lasts 60-600 s, has at least 3 pitched tracks and one drum track
  (channel 10), and is in 4/4 for at least 90% of its length, using the per-file facts carried by the score table
  (input contract); a file without a facts value is dropped as `facts_missing`.
- **FR-009**: Each drop MUST be counted under exactly one reason, in this order: `match_score`, `duplicate_track`,
  `msd_mismatch`, `parse`, `duration`, `pitched_tracks`, `drum_track`, `metre`, `facts_missing`.
- **FR-010**: Each kept file MUST get artist fold = sha256("lakh:" + artist key) mod 5 (the digest read as a big-endian
  unsigned integer), where the artist key is the track list's artist name with surrounding spaces stripped and ASCII
  letters lowercased.

**Labels and tiers (rules 2.1-2.4)**

- **FR-011**: T1 MUST be the CD2C label of the track; T2, for a track without T1, its CD2 majority label (field 2),
  with tracks that also carry a minority label (field 3) kept in T2 and counted; T3, for a track without T1 or T2, its
  artist's label when that artist key has at least 3 tracks labelled in T1 or T2 and one label holds at least 70% of
  them.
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

- **FR-016**: For every metric column, every reported population MUST give n known, n unknown and P5, P25, P50, P75,
  P95 over the known values (quantile type 7).
- **FR-017**: `profile` and `descriptive` populations MUST give a 95% bootstrap CI for each of the five quantiles,
  as a percentile interval over 2,000 resamples of artist keys (cluster bootstrap), seeded with the first 8 bytes of
  sha256("3705:" + population name + "|" + metric id), so the result is deterministic.
- **FR-018**: A `profile` genre MUST give five fold rows: for fold k, the five quantiles fitted on the other four folds
  and the held-out n of fold k.
- **FR-019**: The all-genre block MUST cover every kept file, labelled or not, with the same statistics as a `profile`
  genre except fold rows (n known/unknown, quantiles, CIs), plus counts of files per tier and unlabelled.
- **FR-020**: When the Last.fm export is given, the funk set {"funk", "p-funk"} and the industrial set {"industrial",
  "industrial metal", "industrial rock"} MUST be built by exact casefolded match with the scale-free rule (tag value >=
  0.5 x the track's strongest tag value, tag in the track's top 3 by value, at least 3 tags), excluding tracks in both
  sets; each set reports n, its T1/T2/T3 label distribution and, only when n >= 100, descriptive quantiles with CIs.
  The block MUST be marked "research statistics only, licence unverified (S1264)" and MUST never carry a profile status.

**Output**

- **FR-021**: The command MUST write one versioned file, `resources/analysis/statistics/lakh-genre-statistics-v1.json`,
  with a schema id and version, the rules-file sha256, every input sha256, the scorer sha from the score table, the
  attribution block (S1261 Lakh MIDI Dataset, CC-BY 4.0, Raffel 2016; S1262 Million Song Dataset, Bertin-Mahieux et al.
  2011; S1263 tagtraum genre annotations, Schreiber 2015, research-only and non-commercial; S1264 Last.fm dataset for
  the MSD, licence unverified), the drop counts, the per-tier counts, the shared-name and non-ASCII artist-key counts,
  and the genre, all-genre and Last.fm blocks.
- **FR-022**: The output MUST contain no per-file row, file name, path, MD5, MSD track id, song id, title or artist
  name, and no statistic over fewer than 100 files other than counts.
- **FR-023**: The output MUST be byte-identical for identical inputs: canonical JSON (sorted keys, two-space indent, LF,
  final newline), statistics rounded half-away-from-zero to 6 decimal places in fixed notation with trailing zeros
  removed, counts as integers, missing statistics as `null`, no time stamps and no host data.
- **FR-024**: A later version of the statistics (new inputs, new rules amendment) MUST be a new file version
  (`-v2.json`); `-v1` is never rewritten after it is committed and recorded.
- **FR-025**: The command MUST refuse, with a named error and no output, when an input is missing, a required column
  is absent, the rules hash is wrong, or the output path already exists without `--replace`.

### Key Entities

- **Score table row** (input, MG-3704, MidiGenesis-tmp only): one file's MD5, its metric values (empty = unknown) and
  its corpus facts (parsed, duration, pitched tracks, drum track, 4/4 share); the table carries the scorer sha.
- **Kept file** (in memory only): a file after the corpus rules, with its MSD track, artist key, fold, and T1/T2/T3
  labels.
- **Population**: a set of kept files (a genre at a tier set, all genres, a Last.fm set, a fold-fit set) and its per-metric
  statistics.
- **Genre block**: genre, status (`profile`, `descriptive`, `count_only`), thin flag, tier set, n per tier, statistics,
  fold rows and the T1-only statistics where FR-015 applies.
- **Statistics file**: the one committed aggregate JSON file of FR-021.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: One statistics file is committed whose every CD2C genre has a status, a tier set, counts and a thin flag,
  and whose every `profile` or `descriptive` genre has the five quantiles per metric (AC-1, AC-2).
- **SC-002**: Two runs on the same inputs give byte-identical files, both on the synthetic fixture (test) and on the
  real inputs (recorded sha256 of both runs) (AC-3).
- **SC-003**: A scan of the committed file and the branch diff finds 0 MD5s, MSD track ids, song ids, file paths or
  artist names from the inputs (AC-4).
- **SC-004**: On the synthetic fixture, 100% of planted cases (each drop reason, each tier, each status boundary at 99,
  100, 199 and 200 files, the Last.fm conflict and top-3 rules, the mismatch exclusion) give the hand-computed result.
- **SC-005**: The run on the real inputs reports, for each genre, the observed tier beside the lead's expected tier
  (Rock, Pop, Country T1; Electronic, RnB T1+T2; Metal descriptive) and every difference is sent to research.
- **SC-006**: The metric values in the score table are unchanged by the run (the input sha256 before and after is
  equal), and no metric code changes in the diff.

## Assumptions

- MG-3704 delivers the score table defined in contracts/lakh-score-table.md (MD5 column, scorer sha, metric columns from
  MG-3703, and the five corpus-fact columns). If MG-3704 already applies some section-1 filters, the corresponding drop
  counts here are simply 0 and MG-3704's counts are reported by MG-3704.
- The dataset and label files are in MidiGenesis-tmp (lakh/, msd/, tagtraum/, msd-mismatch/, lastfm/) as downloaded on
  the owner's instruction; the command takes their paths as arguments.
- The Last.fm tag database is SQLite; the product has no SQLite library outside the Qt workspace, so the command reads a
  tab-separated export (track id, tag, value) made once with the `sqlite3` command-line program; the export command is in
  quickstart.md and the export's sha256 is recorded.
- The sources S1261-S1264 are registered on research/paper (01e13b0f3); this feature cites them and adds no source
  register entry.
- The metric screen (rules section 3) and the bounds (section 4) belong to MG-3706; this file reports every metric
  column.
