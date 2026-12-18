# Feature Specification: Drum-part mode for `studio metrics batch` and the Groove MIDI funk drum reference

**Feature Branch**: `feat/mg-3708-groove-drum-reference` (spec folder `specs/3708-mg-3708-groove-drum-reference`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3708 (ledger allocation fe3668a8f; owner approved the Groove download 2026-12-18; lead brief 2026-12-18).
Add a drum-part mode (GM channel 10 / drum tracks) to `studio metrics batch` so single-part rhythm metrics run on the
drum part only, with rows equal to `analyze --all` on a drums-only extract. Then build a descriptive Groove MIDI funk drum
reference following research's plan, and compare the funk 200's drum parts with it. Predecessor MG-3703.

## Context

Research wants to know whether the funk 200's drum parts sit inside or outside the range of human funk drumming on the
registered rhythm metrics. The plan is in research-datasets.md, sections "Groove MIDI drum reference" and "Groove
addendum". The rhythm metrics are texture-wide: they measure every note of the song. To measure a drum part, the batch
command must be able to score the drum part on its own, cut into equal windows. The Groove MIDI Dataset (GMD) is drums
only, played by people on a Roland TD-11 kit whose note numbers are not General MIDI, so the notes are first mapped to
General MIDI with a fixed, hashed table.

This is a **descriptive reference only**. It is not a profile, a score term, a gate or an optimisation target. No edit
is ever aimed at it (decision 244 and the Lakh rules apply). Velocity and microtiming describe human performance; the
charts are quantised by design, so these numbers never steer an edit (decisions 233, 242 and 243).

## Inputs (fixed before any statistic)

| Input | Identity |
|---|---|
| Research plan and addendum | C:/GIT/MidiGenesis-tmp/steer-dialogue/quality-metrics/research-datasets.md, sha256 `8e341126f07e0122dab5a953255d585d827e8b2a9896cae3554d6bc61324006f` (sections "Groove MIDI drum reference: plan" and "Groove addendum") |
| Groove MIDI Dataset | groove-v1.0.0-midionly.zip, sha256 `651cbc524ffb891be1a3e46d89dc82a1cecb09a57c748c7b45b844c4841dcc1e`, unpacked in C:/GIT/MidiGenesis-tmp/groove (never committed) |
| Groove labels | groove/info.csv inside that zip (the drummer, session, style, bpm, beat_type and time_signature columns) |
| Roland-to-GM map | resources/analysis/statistics/groove-roland-to-gm.tsv, taken from the "GM Mapping" column of the Magenta Groove page; its sha256 is recorded in the statistics file and in the plan |
| Funk 200 | C:/GIT/MidiGenesis-tmp/funk/v3-best (the 200 `.mid` files named in status.tsv, sha256 `ad54fd92fb0bde66fb36b2dfb4ecbfb1c77392db60dee284b57052bf972b03ae`), never committed |

## Clarifications

### Session 2026-12-18

- Q: What is the drum part? → A: Every track on MIDI channel 10 (channel index 9), plus every track whose role is Drums
  or Percussion, in the order the song opens. This is the rule the MIDI loader already uses to mark drum tracks.
- Q: Which Roland pitches have no General MIDI equivalent? → A: The page's GM Mapping column shows "N/A" for 22 (HH
  Closed Edge) and 26 (HH Open Edge). As research's plan says, they are dropped and counted. Every other pitch on the
  page maps to itself (the TD-11 uses the GM numbers for those sounds). Pitches not on the page are kept unchanged and
  counted.
- Q: How are windows cut? → A: From bar 0 of the file's own bar grid (its tempo and meter events), in non-overlapping
  runs of N bars. The song's length in bars is the bar of the last drum-note onset plus one. Only complete windows are
  scored; the trailing partial window is counted, not scored. A window keeps the notes whose onset lies inside it,
  shifted so the window starts at tick 0, with any duration cut at the window's end. Sections overlapping the window
  are cut to it and shifted the same way; the drum tracks' control events inside the window are kept and shifted. Empty windows inside the song are
  scored (their metrics are unknown by the metrics' own rules).
- Q: Which Groove files and labels? → A: Beat files only (beat_type `beat`). The style is the primary label (the text
  before `/` in `style`). Funk is the reference; soul and hiphop are shown beside it as neighbours; rock is descriptive
  only. Files in an `eval_session` are excluded and counted. Fill files are not scored; they are counted per drummer for
  the fill/beat file ratio.
- Q: Which quantile rule and bootstrap? → A: Hyndman-Fan type 7. 95% percentile CIs from a file-cluster bootstrap: 2,000
  resamples of the style's files with replacement, all windows of each drawn file, seed 3708. The bootstrap engine is the
  existing statistics module's cluster bootstrap. Drummers are too few (4) to cluster on; their 4 medians are shown.
- Q: Does part mode change the scorer digest? → A: No. The scorer digest stays the MG-3703 digest (registry and
  build); the part, the map hash and the window length are recorded in the summary (FR-007) and the part and window in
  the row columns (FR-005), so tables made with different options are told apart by their summaries.
- Q: What is the exit status when every row fails in part mode? → A: 0, as in MG-3703: failed rows are data and are
  counted in the summary; only usage, list, map and output problems give a non-zero exit.
- Q: How are 16th positions taken for the descriptive microtiming when a bar is not 4/4? → A: Positions are the 16th
  slots 0..15 of a 4/4 bar on the window's grid. Onsets in bars that are not 4/4 are skipped and counted
  (`non_4_4_onsets`). Groove beats are all 4/4.
- Q: Do the descriptive statistics see the same notes as the metrics? → A: Yes: the same extract (drum part, map applied,
  window cut). An onset nearer the next bar's first 16th than to its own bar's last one counts at position 0 of the next
  bar, with a negative offset.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Score only the drum part, in windows (Priority: P1)

A researcher scores a list of MIDI files on the drum part only, cut into 4-bar windows, with a drum-note map applied, and
gets one table row per window that equals `analyze --all` on that window saved as a song of its own.

**Why this priority**: Every other part of the feature reads this table. Without it, rhythm metrics mix drums with the
pitched parts.

**Independent Test**: Score synthetic songs (drums plus pitched parts) with `--part drums`, with and without
`--window-bars 4` and `--drum-map`; for every row, save the same extract as a project file, run `analyze --all` on it and
compare every metric cell.

**Acceptance Scenarios**:

1. **Given** a song with a drum track on channel 10 and pitched tracks, **When** it is scored with `--part drums`,
   **Then** its row equals `analyze --all` on the song with only the drum track(s) kept.
2. **Given** a 9-bar drum part, **When** it is scored with `--part drums --window-bars 4`, **Then** there are 2 window
   rows (bars 0-3 and 4-7), each equal to `analyze --all` on its extract, and the trailing 1-bar window is counted in the
   summary, not scored.
3. **Given** a drum map that sends 22 to nothing and 40 to 38, **When** a song is scored with it, **Then** notes on 22
   are removed and counted in the row's dropped_notes, notes on 40 are scored as 38, and the map's sha256 appears in the
   summary.
4. **Given** a song with no drum notes, **When** it is scored with `--part drums`, **Then** its row says
   `error: drum-part: ...`, every status cell is `not scored`, and the run goes on.
5. **Given** the same list, **When** the command is run twice, from another folder, or with `--jobs 4`, **Then** the
   tables are byte-identical.
6. **Given** no new option, **When** the MG-3703 command is run, **Then** its table is byte-identical to MG-3703's.

---

### User Story 2 - The Groove funk drum reference (Priority: P2)

A researcher builds the Groove beat list from info.csv, scores it and the funk 200 in 4-bar drum windows, and writes one
statistics file of aggregates: per style and metric the median, P5 and P95 with file-cluster bootstrap CIs, the 4
drummer medians, the counts, and the funk 200's share of windows outside the Groove funk P5-P95.

**Why this priority**: It answers research's question, but it needs Story 1's table.

**Independent Test**: Run the list and stats steps on a synthetic info.csv and synthetic window tables with known values
and check every count, quantile, share and the byte-identical rerun.

**Acceptance Scenarios**:

1. **Given** an info.csv, **When** the list step runs, **Then** it lists the beat files of the four styles (funk, soul,
   hiphop, rock) outside eval sessions, with drummer and style, and reports the excluded eval files and the fill and beat
   file counts per drummer.
2. **Given** the Groove and funk 200 window tables, **When** the stats step runs, **Then** the statistics file has, per
   style and for each of the 9 named rhythm metrics, n windows, n files, median, P5, P95, their 95% CIs and the drummer
   medians, and for the funk 200 the share of windows outside the Groove funk P5-P95 (with the count of windows where
   the metric is unknown).
3. **Given** the same inputs, **When** the stats step runs twice, **Then** the files are byte-identical.
4. **Given** the statistics file, **When** it is read, **Then** it holds no file name, path, per-song or per-window row,
   and carries the S1265 attribution and the "not a quality measure, not a target" interpretation.

---

### User Story 3 - Descriptive human-performance statistics (Priority: P3)

The same statistics file reports research's addendum statistics for the Groove styles, labelled descriptive only:
ghost-note share and velocity gap, hi-hat velocity IQR, microtiming mean and SD per 16th position for kick, snare and
hat, and the fill/beat file ratio per drummer.

**Why this priority**: Music asked for them, but they never steer an edit.

**Independent Test**: Synthetic windows with planted velocities and onset offsets give the expected ghost share, gap,
IQR and per-position microtiming.

**Acceptance Scenarios**:

1. **Given** a window whose snare hits have velocities 100, 100, 30, 100, **When** it is described, **Then** the ghost
   share is 0.25 and the velocity gap is 70.
2. **Given** a window without ghost hits, **When** it is described, **Then** the velocity gap is unknown (null) and the
   ghost share is 0.
3. **Given** a window whose kick hits are 10 ms late at position 0, **When** it is described, **Then** the kick's
   position-0 microtiming mean is 10 ms.

### Edge Cases

- A list entry whose drum part is empty: failed row `error: drum-part: ...`; the run continues.
- A drum part shorter than one window: one failed row `error: window: ...`; counted.
- A drum map line that is not two pitches 0..127 (or an empty / `-` target), or a duplicate source pitch: refused before
  scoring (exit 5), with the line number.
- `--window-bars` or `--drum-map` without `--part drums`, `--part` with any value but `drums`, `--part drums` with
  `--lead-lane-from`, `--window-bars` outside 1..64: usage errors (exit 2).
- A song with a meter change inside a window: the window keeps the meters shifted to its own bar 0.
- A note that starts before a window and sounds into it: not in that window (onsets define windows).
- A Groove file listed in info.csv but missing on disk: a failed row in the table; the stats step counts it.
- Every row failing in part mode: exit 0 with the failures counted in the summary (as MG-3703).
- A metric unknown in a window: left out of that metric's statistics and counted as unknown.
- A style with fewer than 2 files: statistics written, CIs null, flagged thin.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio metrics batch` MUST accept `--part drums`. The drum part is every track on channel 10 (index 9) or
  with role Drums or Percussion, kept in song order; every other track, and every control event outside the drum part,
  is removed before scoring, and so are chords and motifs (they describe the pitched parts). Sections, tempo, meter, key
  and metadata are kept.
- **FR-002**: `--drum-map FILE` (needs `--part drums`) MUST read lines `FROM<TAB>TO`, FROM and TO MIDI pitches 0..127, TO
  empty or `-` meaning drop. Blank and `#` lines are skipped and trailing CRs removed. A malformed line or a repeated FROM
  is refused before any scoring with `studio.validation.drum_map` (exit 5). Drum notes whose pitch is listed are moved
  to TO or dropped; unlisted pitches stay. The map's sha256 MUST be recorded in the summary.
- **FR-003**: `--window-bars N` (needs `--part drums`, N 1..64) MUST cut the drum part as stated in Clarifications and
  write one row per complete window, in window order, after the map is applied.
- **FR-004**: Every row MUST equal `midigenesis analyze --all` on the same extract (drum part, mapped, windowed) saved as
  a project file: same value text for known metrics, same explanation for unknown ones.
- **FR-005**: In part mode the table MUST have the columns `file sha256 scorer_sha256 lead_track part window
  window_start_bar notes dropped_notes row_status`, then the metric and status columns of MG-3703. `part` is `drums`;
  `window` is the 0-based window index (empty without windows); `window_start_bar` the window's first bar in the source
  (empty without windows); `notes` the drum notes scored; `dropped_notes` the notes the map dropped (in the window, or in
  the file without windows). A failed row has empty window cells and `not scored` statuses.
- **FR-006**: Without `--part`, `--drum-map` and `--window-bars`, the table and summary MUST stay byte-identical to
  MG-3703.
- **FR-007**: The scorer digest MUST stay the MG-3703 digest. The summary MUST add, in part mode, `part`, `drum_map_sha256` (absent without a map), `window_bars` (absent
  without windows), `windows` (rows scored) and `partial_windows_skipped`.
- **FR-008**: Part-mode tables MUST be byte-identical across reruns, working folders and `--jobs` values.
- **FR-009**: The drum-part and window extraction MUST live in the Qt-free core and change no metric's computation.
- **FR-010**: `mg_evidence groove-reference list --info INFO.csv --out LIST.tsv --counts COUNTS.json` MUST write a batch
  list (the file relative to the list's own folder, then tab, drummer, style) of the beat files of the styles funk, soul,
  hiphop and rock outside eval sessions, in info.csv order, and a counts file: beats and fills per drummer and style,
  eval files excluded, and the fill/beat file ratio per drummer. The list stays outside every repository.
- **FR-011**: The Roland-to-GM map MUST be committed as resources/analysis/statistics/groove-roland-to-gm.tsv with the
  rows 22 and 26 dropped and every other page pitch mapped to itself, and its sha256 MUST be in the statistics file.
- **FR-012**: `mg_evidence groove-reference stats` MUST read the Groove window table, the list, the counts file, the
  funk 200 window table, the map and the source MIDI files (for the descriptive statistics) and write
  resources/analysis/statistics/groove-drum-reference-v1.json (canonical JSON: sorted keys, two-space indent, LF, numbers
  rounded to 6 decimals).
- **FR-013**: For each style and each of the 9 metrics (rhythm.syncopation, rhythm.onset_entropy,
  rhythm.lhl_syncopation, rhythm.pattern_similarity, rhythm.groove_consistency, rhythm.density_consistency,
  rhythm.meter_coherence, rhythm.diversity, rhythm.measured_swing_ratio) the file MUST give n windows (known), n unknown,
  n files, median, P5, P95 (type 7), 95% file-cluster bootstrap CIs for each (2,000 resamples, seed 3708), the median
  per drummer, and `thin` when the style has fewer than 2 files (CIs null then). A Groove window enters a style's
  statistics when its row status is `ok` and its `file` cell matches a list entry, whose style it takes; files whose row
  failed are counted in `files_failed`.
- **FR-014**: The funk 200 are the 200 `.mid` files named in the `file` column of funk/v3-best/status.tsv (pinned in
  Inputs), scored with `--part drums --window-bars 4` and no map. For them the file MUST give, per metric, n windows (known), n unknown and the share of known
  windows below the Groove funk P5 and above its P95 (and their sum). Windows equal to a bound are inside.
- **FR-015**: The descriptive block (label: "human performance; the charts are quantised by design; not a target") MUST
  give, per Groove style, over its windows: ghost-note share and velocity gap (snare 38 and 40; ghost = velocity < 0.5 x
  the window's median snare velocity; gap = median non-ghost minus median ghost velocity, unknown without ghosts or
  without non-ghosts; a window without snare hits is unknown), hi-hat velocity IQR (42, 46 and 44; type 7; unknown with
  fewer than 2 hits), and microtiming per 16th position 0..15 for kick (35, 36), snare (38, 40, as the addendum defines snare) and hat (42, 44, 46):
  mean and sample SD (n - 1 divisor; null with fewer than 2 onsets) in ms of each onset's offset from the nearest 16th grid point (positive = late), on 4/4 bars only (other
  onsets skipped and counted as `non_4_4_onsets`). Each is summarised by its
  median and P5-P95 over windows (ghost share, gap, IQR) or pooled over onsets (microtiming: n, mean, SD per position),
  plus the fill/beat file ratio per drummer. Kick-bass interlock and an anticipation metric are not computed.
- **FR-016**: The statistics file MUST carry the inputs' hashes (research file, zip, map, both window tables' scorer
  sha256, funk 200 status.tsv), the S1265 attribution (Groove MIDI Dataset, CC BY 4.0, Gillick et al. ICML 2019), the
  allowed-claim sentence and the interpretation "descriptive reference; not a profile, gate, score term or target". It
  MUST NOT hold any file name, path, per-file or per-window value.
- **FR-016a**: (research rulings 2026-12-18) The file MUST also carry the step-by-step membership count per style
  (`counts.membership`: info.csv beats, eval_session excluded, listed, shorter than one window, scored, scored per
  drummer), the citation wording "compared with N funk beats played by D session drummers in the Groove MIDI Dataset
  (Gillick et al. 2019, CC BY 4.0; S1265)", the two limits ("4 drummers is a very small reference"; "human performance
  versus composed (quantised) charts"), "no pass/fail and no score built from it", the rough-interval label, and the
  visibility rule (not shown to Music until v4's edit passes and blind set are hashed).
- **FR-016b**: (research acceptance 2026-12-18, reporting fixes; counts and labels only, no metric number changes)
  Every funk 200 share MUST stand beside the reference files and windows per drummer, with a descriptive
  leave-one-drummer-out sensitivity (the share recomputed against the range without each drummer). A share that moves by
  more than 0.10 when the largest drummer (by reference windows; drummer8 in the Groove funk set) is removed MUST carry
  the label "mostly one drummer", and the citation sentence MUST say so. A metric unknown on more than 10% of reference
  windows MUST be reported as "not applicable (unknown on P% of reference windows)" with no share.
- **FR-017**: Re-running the stats step on the same inputs MUST give a byte-identical file.
- **FR-018**: No metric's value, unknown rule or registry entry changes; no profile, gate or optimisation target reads
  the statistics file.

### Key Entities

- **Drum part**: the drum tracks of a song as opened for analysis, after the optional drum map.
- **Window**: N consecutive bars of the drum part from the file's own grid, shifted to bar 0.
- **Window row**: one table row per window, with its metric values and statuses.
- **Groove list**: the selected beat files with drummer and style (outside the repository).
- **Statistics file**: aggregates only, versioned, with attribution and input hashes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of drum-part and window rows on the synthetic test songs equal `analyze --all` on their extracts,
  cell by cell.
- **SC-002**: Reruns, other working folders and `--jobs 1`/`4` give byte-identical tables; two stats runs give
  byte-identical statistics files.
- **SC-003**: The MG-3703 table without the new options is byte-identical before and after this feature (existing
  MG-3703 tests pass unchanged).
- **SC-004**: The real run scores all selected Groove beat files and the 200 funk songs; every failed file is counted.
- **SC-005**: The committed statistics file contains no path, file name or per-window value (checked by a test on the
  synthetic output and by a scan of the real file before commit).
- **SC-006**: The synthetic descriptive cases (ghost share 0.25 and gap 70; no-ghost gap unknown; +10 ms kick at
  position 0) give exactly the planted values.

## Assumptions

- The funk 200 drum parts are on channel 10 (MidiGenesis exports drums there). Their drum notes are already General
  MIDI, so they are scored without the map; the Groove files are scored with it.
- Groove's MIDI files carry their own tempo and 4/4 meter events; the bar grid comes from them, not from info.csv's bpm.
- Microtiming uses the file's own tempo map for milliseconds; the 16th grid is the meter-aware grid of the window.
- The real-data run happens once, offline, in MidiGenesis-tmp; only the statistics file and the map reach the
  repository.
- Allowed claim: "the funk 200's drum parts sit inside or outside the range of N human funk beats by 4 drummers on metric
  M". No claim about quality or about funk drumming in general.
