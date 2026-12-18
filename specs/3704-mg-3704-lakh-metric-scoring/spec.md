# Feature Specification: Score the Lakh MIDI Dataset with every metric (statistics only)

**Feature Branch**: `feat/mg-3704-lakh-scoring` (spec folder `specs/3704-mg-3704-lakh-metric-scoring`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3704 (allocated in dc9c91626; owner amendment 2026-12-18 in CLAUDE.md, 31796961f: "the Lakh MIDI Dataset
... may be scored offline to derive metric statistics for a cross-genre CHART score. The files stay outside every
repository, in MidiGenesis-tmp, are never committed, shared, rendered or used to generate, copy or imitate music, and only
aggregate statistics with the dataset's attribution are kept"). Corpus rules from research's
`C:/GIT/MidiGenesis-tmp/steer-dialogue/quality-metrics/research-lakh.md` sections 1, 2.4-2.5, 7 and 8 (the mismatch
exclusion of section 8 added by the lead, 2026-12-18). Predecessor MG-3703 (`studio metrics batch`). Successors MG-3705
(genre statistics), MG-3706 (cross-genre profile) and MG-3707 (its gate).

## Context

Research needs per-file values of every registered metric over a population of human-written MIDI transcriptions, so
that MG-3705 can compute per-genre distributions and MG-3706 one-sided range terms. The owner approved the Lakh MIDI
Dataset (LMD) for this, offline and statistics only. The dataset and its companion files are already downloaded into
`C:/GIT/MidiGenesis-tmp/lakh` (owner instruction); their sha256 values are listed in `lmd_full.tar.gz.sha256` there.

This feature does three things: (1) selects the scored corpus from the dataset by research's fixed rules, counting every
dropped file by reason; (2) scores the selected files with `studio metrics batch` (MG-3703), unchanged; (3) produces an
aggregate summary (counts only) that may be committed, with the dataset attribution. Per-file tables stay in
MidiGenesis-tmp. Genre labels and genre statistics belong to MG-3705 and are out of scope here.

## Clarifications

### Session 2026-12-18

- Q: Is only the matched, filtered set scored, or all of lmd_full? → A (lead, 2026-12-18): two stages. **Stage 1, the
  gating stage:** the matched, filtered set (about 18k files after the mismatch exclusion and one-per-track, then the
  validity filters) is scored first; MG-3705 needs it. **Stage 2, background:** every other file of lmd_full (about
  178,561 files in total) is scored afterwards, with no selection or validity filter. It never blocks MG-3705 and feeds
  only an optional all-Lakh reference with no genre. Acceptance keeps "all parseable files scored" across both stages,
  with stage 1 reported on its own; refused and unparseable files are counted per stage.
- Q: Are the MSD mismatch tracks excluded? → A (lead, from research-lakh.md section 8): yes, as an input step before the
  one-per-track step, across every tier; research expects 895 files removed and 18,110 left before the validity filters.
- Q: Which casefolding defines the artist key, given that research's planning counts used a full Unicode casefold? → A
  (agent default, reversible): ASCII and simple one-to-one case folding of the Latin-1 Supplement, Latin Extended-A,
  Greek and Cyrillic uppercase letters, nothing else; the selection reports how many kept tracks have an artist name
  with a letter outside those blocks or a character that full casefolding would expand (such as `ß`). The fold written
  in corpus.tsv is authoritative: MG-3705 reads it and never recomputes folds.
- Q: Must corpus.tsv carry the artist key itself? → A (lead relaying research's acceptance condition, 2026-12-18):
  yes, the casefolded key as a column beside the fold, plus artist_keys.tsv for every MSD track; both stay in
  MidiGenesis-tmp.
- Q: Which lead lane do lead-lane metrics use on Lakh files? → A (lead, 2026-12-18, for MG-3705/3706): MG-3706's
  declared rule `mg3706-highest-median-30pct-v1`, implemented once here as a shared Qt-free function (FR-017):
  the highest-median-pitch pitched (non-drum) track with at least 30% bar coverage; ties go to the lower track index; no
  qualifying track means no lead. corpus.tsv gains `lead_track` and `lead_median_pitch` (empty when there is no lead);
  stage 1 is scored with that lead map (`--lead-lane-from`) and its summary records `lead_rule`.
- Q: Is a "pitched track" an SMF chunk or a part? → A (agent decision at implement, reversible, reported to the lead
  and research): a (chunk, channel) pair. On the real data the chunk reading dropped 7,144 of 18,110 files as "fewer than
  3 pitched tracks", because 16,336 of the 45,129 matched files are format 0 (one chunk holding every channel); the
  rule's intent (instrument parts, with drums named by channel 10) needs the pair.
- Q: How does the stage 1 lead map name the lead track? → A (lead, 2026-12-18, after the first real selection found
  3,464 of 13,733 lead tracks with empty or shared names): by index, `#N` (MG-3703 c4f5d6d013), the same
  Composition::tracks index lakh-select's lead_track holds; a test checks both pick the same track in format 0 and 1.
- Q: Is stage 2 run? → A (research, research-lakh.md section 21, under owner decision 248 "tuned on good data", relayed
  by the lead 2026-12-18): no. The 164,828 lmd_full files outside the stage 1 corpus are listed in rest.tsv and counted
  in selection.json, never scored. This supersedes the stage 2 parts of the first clarification, User Story 2b, FR-009's
  stage 2 run, SC-004b and tasks T014 and the stage 2 summary; "all parseable files scored" now means every stage 1 file.
- Q: In a multi-track file, which tempo and time-signature events count? → A: events from every track chunk, merged by
  tick; at equal ticks the event of the later track chunk (then the later event in that chunk) wins.
- Q: What does the 1,000-file determinism check compare? → A: two stage 1 batch runs over sample1000.tsv, the first with
  `--jobs 1` and the second with `--jobs 4`; their table sha256 values must be equal, and both are recorded.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Select the scored corpus by research's rules (Priority: P1)

The research lead (or the engineering agent running the job for research) runs one selection command over the Lakh
folder and gets the list of files to score, each with its MSD track, match score and artist fold, plus a summary that
counts every file removed at each step and why.

**Why this priority**: Every later statistic depends on the corpus being exactly the one research fixed before any
metric value was seen. Without it nothing else can run.

**Independent Test**: Run the selection on a synthetic Lakh-shaped folder (a few generated MIDI files, a small match
score file, track list and mismatch list built by the test) and compare the selected list and drop counts with the
expected values worked out by hand.

**Acceptance Scenarios**:

1. **Given** a match-score file where one MIDI file matches two MSD tracks, **When** the selection runs, **Then** the
   file is assigned only to the track with the higher score.
2. **Given** two MIDI files matching the same MSD track, **When** the selection runs, **Then** only the higher-scoring
   one is kept, and on equal scores the one with the smaller MD5; the other is counted under "duplicate per track".
3. **Given** an MSD track named in the mismatch list, **When** the selection runs, **Then** every file whose best track is
   that track is removed before the one-per-track step and counted under "MSD mismatch".
4. **Given** a file whose best score is below 0.5, **When** the selection runs, **Then** it is removed and counted under
   "score below 0.5".
5. **Given** files that are unparseable, shorter than 60 s, longer than 600 s, with fewer than 3 pitched tracks, with no
   drum track, or in 4/4 for less than 90% of their length, **When** the selection runs, **Then** each is removed and
   counted under exactly one reason (the first failing check in the fixed order).
6. **Given** two tracks by the same artist (artist names equal after casefolding and stripping surrounding spaces),
   **When** folds are assigned, **Then** both get the same fold.
7. **Given** an input file whose sha256 differs from the recorded value, **When** the selection runs, **Then** it
   refuses before reading any MIDI file.

---

### User Story 2 - Score the selected corpus with every metric (Priority: P1)

The operator feeds the selected list to `studio metrics batch --all` and gets one table with every registered metric per
file, written into MidiGenesis-tmp.

**Why this priority**: The per-file table is the input to MG-3705.

**Independent Test**: The quickstart run on the real dataset (outside the build and tests) produces the table; a rerun of
the batch over a fixed 1,000-file sample gives a byte-identical table.

**Acceptance Scenarios**:

1. **Given** the selected list, **When** the batch runs, **Then** every selected file has one row, and the summary counts
   scored and failed rows.
2. **Given** the 1,000-file sample list (the first 1,000 selected files in list order), **When** the batch runs twice,
   **Then** the two tables have the same sha256.

---

### User Story 2b - Score the rest of lmd_full in the background (Priority: P3)

After stage 1, the operator scores every lmd_full file not in the stage 1 corpus (stage 2) with the same batch command,
so that an optional all-Lakh reference (no genre) exists and every parseable file has been scored.

**Why this priority**: It never blocks MG-3705; it completes the "all parseable files scored" acceptance.

**Independent Test**: On the synthetic folder, the stage 2 list holds exactly the files of `lmd_full/` that are not in
the stage 1 corpus, and stage 1 plus stage 2 cover every file once.

**Acceptance Scenarios**:

1. **Given** the stage 1 corpus, **When** the selection runs, **Then** it also writes the stage 2 list: every `.mid`
   file under `lmd_full/` whose MD5 is not in the corpus, in ascending MD5 order, with no filter applied.
2. **Given** both stage tables, **When** the summary runs, **Then** it reports scored and failed rows per stage, and the
   stage 1 numbers on their own.

---

### User Story 3 - Commit only aggregate counts and attribution (Priority: P2)

The operator turns the selection summary and the per-file table into an aggregate summary (counts and the metric
known/unknown counts) and commits only that, with the dataset attribution.

**Why this priority**: The owner's rule allows only aggregate statistics with attribution in any repository.

**Independent Test**: Run the summary on a synthetic table and check that its output holds no file name, path, MD5,
MSD track id, artist name or per-file value, only counts.

**Acceptance Scenarios**:

1. **Given** a selection summary and a scored table, **When** the summary runs, **Then** its output holds the drop counts
   per reason, the counts per fold, the scored and failed row counts, and per metric the known and unknown counts, and
   nothing that names a file, track or artist.
2. **Given** the committed evidence, **When** a reviewer reads it, **Then** it names the sources S1261 (Lakh, CC-BY 4.0),
   S1262 (MSD), S1263 (tagtraum) and S1264 (Last.fm, licence unverified) with the input sha256 values.

### Edge Cases

- A MIDI file listed in the match scores but missing from `lmd_full/` is counted under "missing file", never an error
  that stops the run.
- An MSD track in the match scores but missing from the track list has no artist: it is counted under "no artist" and
  removed (folds need an artist), after the one-per-track step.
- A file with no time signature event is 4/4 for its whole length (the MIDI default).
- A file with no tempo event runs at 120 BPM (the MIDI default); length is computed from the tempo map in seconds up to
  the last note-off or end-of-track event, whichever is later.
- Lines of the mismatch list that do not have the form `ERROR: <SONGID TRACKID> ...` are ignored and counted.
- An existing output file is refused without `--overwrite`.
- A file the selection parses but the batch scorer refuses stays in the corpus; it appears as a failed row
  (`error: parse` or `error: io`) in the stage table and is counted in that stage's failed rows.
- The score distribution is reported even though the 0.5 cut is expected to remove nothing (research measured all best
  scores >= 0.58).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A selection command `mg_evidence lakh-select --root LAKH --out-dir DIR [--overwrite]` MUST read only these
  inputs under LAKH: `match_scores.json`, `msd/unique_tracks.txt`, `msd-mismatch/sid_mismatches.txt`, the sha256 list
  `lmd_full.tar.gz.sha256`, the listing of `lmd_full/` (for the stage 2 list) and the MIDI files `lmd_full/<first md5 hex char>/<md5>.mid`.
- **FR-002**: Before reading any MIDI file, the command MUST check the sha256 of `match_scores.json`,
  `msd/unique_tracks.txt` and `msd-mismatch/sid_mismatches.txt` against `lmd_full.tar.gz.sha256` and refuse on any
  difference or missing entry.
- **FR-003**: Steps, in this fixed order, each counting what it removes: (1) best track per file: each MD5 is assigned to
  its single highest-scoring MSD track (ties: the smaller track id); (2) score: keep best score >= 0.5; (3) MSD mismatch:
  remove files whose best track is named in the mismatch list; (4) one file per track: keep the highest score, ties the
  smallest MD5; (5) artist: remove tracks with no track-list entry; (6) validity, per file, first failing check counted:
  missing file, parse failure, length outside 60-600 s, fewer than 3 pitched tracks, no drum track, 4/4 for less than 90%
  of the length.
- **FR-004**: A pitched track is a (track chunk, channel) pair holding at least one note on a channel other than 10
  (channel index 9), so a format 0 file counts its channels as tracks; a drum track is any note on channel 10.
- **FR-004b**: Tempo and time-signature events are read from every track chunk and merged by tick; at equal ticks the
  later track chunk's event (then the later event within it) wins.
- **FR-005**: The 4/4 share is the share of the file's length in ticks (from 0 to the end used in FR-006's length)
  governed by a 4/4 time signature, with no event meaning 4/4.
- **FR-006**: Length in seconds is the time of the last note-off or end-of-track event under the tempo map (120 BPM
  before the first tempo event).
- **FR-007**: The artist key is the artist name field of `unique_tracks.txt` (fourth `<SEP>` field is the title, third
  is the artist), with surrounding spaces stripped and casefolded (ASCII plus simple one-to-one folding of the Latin-1
  Supplement, Latin Extended-A, Greek and Cyrillic uppercase letters; the count of kept tracks whose name has a letter
  outside those rules is reported in selection.json); the fold is the sha256 of the UTF-8 text
  `lakh:` + key, read as a big-endian unsigned number, mod 5.
- **FR-008**: The command MUST write into DIR: `corpus.tsv` (header; one row per kept file in ascending MD5 order with the
  absolute file path, MD5, MSD track id, match score, fold, artist key; research's condition 2026-12-18: MG-3705's T3
  tier uses the same key), `artist_keys.tsv` (header; `track` and `artist_key` for every line of unique_tracks.txt, in
  file order, so MG-3705 can key artists outside the corpus the same way; the key is written escaped: `\` as `\\`, a tab
  as `\t`), `sample1000.tsv` (the first 1,000 rows of corpus.tsv),
  `rest.tsv` (stage 2: header; the absolute path and MD5 of every `.mid` file under `lmd_full/` whose MD5 is not in
  corpus.tsv, ascending MD5, no filter),
  and `selection.json` (schema `mg.lakh.selection.v1`: input sha256 values, the count after every step and the count
  removed per reason, the best-score distribution as 20 counts, bin k holding scores in [0.05k, 0.05(k+1)) and the last bin also holding
  1.0, the count of mismatch-list lines
  not parsed, the kept count per fold, the number of distinct artist keys, the number of `.mid` files found under
  `lmd_full/` and the stage 2 row count).
- **FR-009**: Scoring MUST use `studio metrics batch --list LIST --all --out TABLE` as built by MG-3703 with no change
  to any metric (each list's first column is the path, so corpus.tsv and rest.tsv are valid lists): stage 1 over
  corpus.tsv first, stage 2 over rest.tsv afterwards in the background. Stage 2 never blocks MG-3705.
- **FR-010**: A summary command `mg_evidence lakh-summary --selection selection.json --table table.tsv [--rest-table
  rest-table.tsv] --out summary.json [--overwrite]` MUST write (schema `mg.lakh.summary.v1`) the selection counts and,
  per stage (stage 1 always, stage 2 when its table is given), the table's scorer sha256, the scored and failed row
  counts, the failed rows counted by reason word, and per metric the known and unknown counts. It MUST refuse (exit 5)
  a table whose header is not the MG-3703 form or whose `scorer_sha256` differs between rows.
  It MUST write no file path, MD5, track id, artist or per-file value.
- **FR-011**: Both commands MUST be offline (no network), deterministic (the same inputs give byte-identical outputs),
  and MUST write each output through a temporary file renamed into place.
- **FR-012**: The selection and summary logic MUST live in Qt-free C++ (mg_evidence links mg_core only).
- **FR-013**: Committed evidence for this feature MUST hold only `summary.json`-level counts, the input sha256 values,
  the sample table's sha256 for both runs and the attribution of S1261-S1264; no per-file row, path list or dataset
  file enters any repository.
- **FR-014**: The build, the tests and the gates MUST never read or download the dataset; in-repo tests use synthetic
  MIDI and synthetic companion files generated by the test.
- **FR-015**: Exit codes follow mg_evidence: 0 written, 2 usage, 3 I/O, 5 validation (sha256 mismatch, malformed
  match-score file), 7 output exists.
- **FR-017**: The lead-lane rule `mg3706-highest-median-30pct-v1` MUST be one Qt-free function in the core library
  (MG-3706 reuses it): over the song as `analyze` opens it, a pitched track has at least one note and a role other than
  drums or percussion; the song's bars run from bar 0 to the bar of the last tick any note sounds; a track's bar
  coverage is the share of those bars in which one of its notes sounds; its median pitch is the median of its note
  pitches (even count: mean of the middle two). The lead is the pitched track with coverage >= 30% and the highest
  median; ties go to the lower index in the song's track list; none qualifying = no lead.
- **FR-018**: `lakh-select` MUST add to corpus.tsv the columns `lead_track` (index or empty), `lead_median_pitch` (or
  empty) and `lead_name` (escaped), and write `lead_map.tsv` and `sample1000_lead_map.tsv` (a `# lead rule <name>` line,
  then `path<TAB>#N` for every kept file with a lead, N being the lead's index in Composition::tracks as MG-3703's
  loader opens the song, format 0 split per channel; MG-3703 selects a lead by that index). selection.json counts mapped
  files, files with no lead and files the song loader refuses. Stage 1 is scored with `--lead-lane-from lead_map.tsv`;
  `lakh-summary` records per stage the mapped row count and, for stage 1 when rows are mapped, `lead_rule`.
- **FR-019**: `mg_evidence lakh-lead-map --list LIST --out MAP` MUST write the same `#N` lead map (FR-018) for any
  batch list (lead addition 2026-12-18: GigaMIDI early scoring, MG-3710), and report entries, mapped, no-lead and
  load-failure counts.
- **FR-016**: `lakh-select` MUST refuse (exit 5) an `--out-dir` that lies inside a Git working tree (a `.git` entry in
  it or any parent folder), so per-file outputs cannot be written into a repository by mistake.

### Key Entities

- **Selected file**: one MIDI file kept by FR-003, with its MD5, MSD track id, best match score, artist key and fold.
- **Selection summary**: counts per step and per drop reason, score bins, fold counts, input sha256 values.
- **Scored table**: the MG-3703 table over the selected files (stays in MidiGenesis-tmp).
- **Stage 2 list**: every other lmd_full file, unfiltered, scored in the background.
- **Aggregate summary**: counts only, the one artifact allowed in the repository.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the synthetic test folder, the selected list and every drop count equal the hand-computed values.
- **SC-002**: On the real dataset, the mismatch step removes 895 files and leaves 18,110 files after the one-per-track
  step (research's count, section 8); any difference is reported with both numbers.
- **SC-003**: Two batch runs over the 1,000-file sample (`--jobs 1` and `--jobs 4`) give tables with the same sha256; two selection runs give
  byte-identical outputs.
- **SC-004**: Every selected file is accounted for: scored rows plus failed rows equal the corpus size, and every drop
  is counted under exactly one reason (the kept count plus every removed count equals the number of distinct
  MD5s in the match-score file, 45,129 expected).
- **SC-004b**: Across both stages, every `.mid` file under `lmd_full/` is in exactly one stage list, and every parseable
  file has a scored row; refused and unparseable files are counted per stage.
- **SC-005**: The committed evidence holds no file name, MD5, track id or artist (checked by a search of the committed
  files for 32-hex-digit strings and `TR` track ids).
- **SC-006**: No registered metric's value, unknown rule or registry entry changes (the batch scorer sha256 equals the
  MG-3703 build's for the same commit and registry).

## Assumptions

- `studio metrics batch` (MG-3703) is merged before implementation; this feature does not change it.
- The artist key is the casefolded name because unique_tracks.txt has no artist id (research-lakh.md section 7).
  Casefolding is limited (see Clarifications); names differing only in case outside the folded blocks map to different
  keys, a limitation whose size is reported.
- LMD-full outside the stage 1 corpus is scored only in stage 2 and only for an all-Lakh reference with no genre
  (lead clarification 2026-12-18); per-genre statistics use stage 1 only.
- Running the full scoring on the real dataset is an operator step in the quickstart, not a test; it reads files only
  under MidiGenesis-tmp and writes only there.
- Genre labels, tiers and Last.fm tags (research-lakh.md sections 2.4-2.5) are MG-3705; this feature only records the
  artist folds they depend on.
