# Feature Specification: A finished song names the marks that had no effect

**Feature Branch**: `feat/mg-4187-4188-chart-marks` (spec folder `specs/4188-mg-4188-ignored-marks-in-the-summary`)

**Created**: 2026-12-23

**Status**: Draft

**Input**: User description: "MG-4188 (ledger row 'A finished song names the marks that had no effect'; predecessor MG-3907; research R22, 2026-12-22). The chart remarks chart.mark.short_ignored and chart.velocity.not_carried exist (and MG-4187 adds chart.mark.exact_ignored, chart.option.len_unused, chart.option.copy_unused and chart.swing.compound_metre), but neither a factory song's record nor the run's summary shows them. AC-1 the record and the summary name the song, the remark and the number of notes [planted: not shown]; AC-2 the song stays finished, no state changes; AC-3 a song without such a remark has the same record as today."

## Clarifications

### Session 2026-12-23

Autonomous run (no one to ask): each answer is the recommended default, recorded as a reversible agent decision.

- Q: Where does a song's record keep the entries: a new event kind, or the "remarks" list the post step already
  writes for MG-4253? → A: The existing "remarks" list: post.json gains the entries after the remarks already there
  (written only when the list is not empty), and a rebuild's event data "remarks" carries those of the rebuilt chart.
  No new event kind and no schema version change.
- Q: What is "the run's summary"? → A: The places that already list a run's songs and their remarks: the song list
  read from a run folder, shown by `factory status --run` and the studio's Song factory panel, and the
  `note <code>: ...` lines of `factory post` (standard output) and `factory rebuild` (standard error). A per-code run total
  is added to `factory status --run`; no new file.
- Q: What does the count mean for each code? → A: The number of written notes the remark concerns: notes carrying the
  ignored mark (short_ignored), notes on the listed lines that play at 100 (not_carried), controls for the control codes
  (outside, ramp_past_end, and rest_only, which counts each line of rests with an `@` as one control), counted as notes or
  controls and labelled with the unit.
- Q: How do the new entries relate to the post step's state and reasons? → A: They never add a reason, so a post step
  that was "ready" stays "ready" and a held one stays held for its own reasons; the song's later states are unchanged.
- Q: Which lines does the factory command print for the entries, "warning ..." or "note ..."? → A: "note <code>: ..."
  lines (since a14dffa501, the lead's decision 4 of 2026-12-23): the entries are notes, not warnings, so FR-003, FR-009
  and "the run's summary" name note lines; MG-4253's filled-row lines stay as they are.
- Q: What does SC-004 prove for a song without remarks: byte identity with the base revision, or the absence of the new
  field? → A: The absence (independent reader, 2026-12-23): core.factory_marks_record shows no "remarks" field for the
  plain charts and the twin check shows equal state, reasons and counts; no base-revision byte comparison is run.
- Q: Do MG-4187's new codes (`chart.mark.exact_ignored`, `chart.option.len_unused`, `chart.option.copy_unused`,
  `chart.swing.compound_metre`) join the entries once MG-4187 is merged? → A: No (lead, 2026-12-23): under MG-4187's
  decision 1 they are notes, not unplayed-control warnings, so they are not in the list the export's `unplayed_controls`
  counts and the entries hold only the five codes of FR-001.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person reading a run sees which songs carry marks that did nothing (Priority: P1)

A person runs a batch of songs through the song factory. Some charts the model wrote use marks or options that the
chart format reads but does not play (a short mark on a G line, an `@` that does not carry to a later line, an `@` on a
line of rests, a control outside its place). Today the chart check warns about these
at export time, but the warning is gone by the time the song is filed: the song's record and the run's summary say
nothing. The person reading the run's summary should see, per song, each such remark and how many notes it concerns,
so they know which finished songs do not sound the way their chart reads.

**Why this priority**: this is the whole feature (ledger AC-1); without it the remarks never reach the person.

**Independent Test**: run the factory's post step on a made-up mock song whose chart has a short mark on a G line;
read the song's record and the run's summary; both name the song, `chart.mark.short_ignored` and the note count.

**Acceptance Scenarios**:

1. **Given** a mock song whose chart has 4 short marks on one G line, **When** the song is finished and filed,
   **Then** the song's post.json "remarks" hold one entry naming `chart.mark.short_ignored`, its chart line and 4 notes, and the
   run's summary lists the song with that code and 4 notes.
2. **Given** a mock song whose chart has two different such remarks, **When** it is filed, **Then** both are listed,
   each with its own code and count, in the order the chart check gives them.
3. **Given** the planted fault "the remark is not written into the record", **When** the test runs, **Then** it fails.

---

### User Story 2 - A remark never changes what happens to the song (Priority: P1)

The remarks are information. A song with such a remark is finished, filed and counted exactly as a song without one:
no hold, no refusal, no retry, no new send, no changed state.

**Why this priority**: ledger AC-2; a remark that held songs would change paid runs and the owner's song ledger.

**Independent Test**: file the same mock song with and without the mark; the song's state and every other field of
its record are the same, and no extra send or event of another kind is recorded.

**Acceptance Scenarios**:

1. **Given** a mock song with a remark, **When** it is filed, **Then** its state is `ready` after the post step
   and `delivered` after delivery, as without the mark,
   and the run's counts of finished, held and failed songs are unchanged.
2. **Given** a run with `--strict-warnings` or any other export option the factory already uses, **When** a song has
   a remark, **Then** the factory's outcome for that song is the same as today.
3. **Given** a song held for another reason whose chart has a remark, **When** it is posted, **Then** the entry is written and
   the only reasons are its own.
4. **Given** a filed song with an entry, **When** it is rebuilt from a chart without the mark, **Then** the song list shows none.

---

### User Story 3 - Songs without remarks keep today's record (Priority: P2)

A song whose chart has none of these remarks gets no new event and no new field in its record, and older records are
read as before.

**Why this priority**: ledger AC-3; approved and filed songs, their hashes and the check of a record must not change.

**Independent Test**: file mock songs without remarks with the feature; post.json and the events carry no "remarks"
field and no new event, and each song's state, reasons and counts equal those of its twin with a remark.

**Acceptance Scenarios**:

1. **Given** a mock song with no remark, **When** it is filed, **Then** its record and events carry no "remarks" field
   and no new event, and the run's summary has no remark lines for it.
2. **Given** a song folder filed before this feature, **When** the record is checked or the summary rebuilt, **Then**
   it checks clean and shows no remarks (none were recorded).

### Edge Cases

- A remark that names lines (for example `chart.velocity.not_carried`): the count is the number of notes on the listed
  lines that play at 100. `chart.velocity.rest_only` counts each line of rests with an `@` as one control. The unit is
  always `notes` or `controls`; no count is invented.
- The same code on several lines: one entry per code per song, with the sum of notes and the list of lines.
- A song whose chart is refused (an error): it is not finished, so this feature adds nothing; its refusal is recorded
  as today.
- A joined song (several replies joined into one chart): the remarks are those of the joined chart that is filed.
- A rebuild of a filed song (the rebuild event): the remarks are those of the rebuilt chart, written in the rebuild
  event's "remarks", not by rewriting record.json or post.json.
- Notes (`chart.note.over_kit`, `chart.note.layer_skipped`) are not unplayed controls; they are not listed by this
  feature (a later entry may add them).
- At most one entry per code, so a song has at most 5 entries; all are kept and all are shown.
- A song filed under check rules before MG-4187 (/3 to /9) is proved again without entries, so the proof finds no difference.
- The summary of marks with no effect does not cover `late_at` (MG-4187) and `louder_hit_lost` (MG-4221): they are not in
  FR-001's list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the post step has checked a song's chart and found no error, whether the song is then ready or held, the
  factory MUST collect the chart check's unplayed-control warnings
  of the filed chart: `chart.mark.short_ignored`, `chart.velocity.not_carried`, `chart.velocity.rest_only`,
  `chart.control.outside` and `chart.control.ramp_past_end` (the same list the export's `unplayed_controls` counts).
- **FR-002**: For each such code the song's record MUST hold one entry with the code, the chart lines it was found on,
  the count and its unit (`notes`, or `controls` for the control codes), as defined in Clarifications. A written note counts
  once: a copy (`PAT b = a`) does not count its base's notes again. On a G line a mark's count is the names after the colon
  that carry it (one name for all hits counts every hit), guitar mute hits included. A refused chart gets no entries, and a
  rebuild replaces a song's entries with those of the rebuilt chart (none when it has none).
- **FR-003**: The run's summary (the run folder's song list and the factory command's `note <code>: ...` lines) MUST list,
  for every song with at least one entry, the song's name, each code and its count, and MUST give a run total per code.
- **FR-004**: Entries MUST be written into the "remarks" list of the post step's post.json, after the remarks already
  there, and into a rebuild event's "remarks"; the list is written only when it is not empty. record.json, once
  written, MUST NOT be rewritten, and no new event kind is added.
- **FR-005**: A remark MUST NOT add a reason, change the post step's state (ready stays ready), the song's state, its
  MIDI bytes or the run's counts, or cause a hold, refusal, retry or send.
- **FR-006**: A song with no such remark MUST get no new event and no new field.
- **FR-007**: Records and run folders written before this feature MUST check clean and read as having no remarks.
- **FR-008**: The entries MUST hold no chart text beyond the code, line numbers and counts (no lyrics, prompt or
  model reply), so a record stays free of outbound content and secrets.
- **FR-009**: The factory command's `note <code>: ...` lines and the run's song list (the studio's Song factory panel)
  MUST show the entries, with the
  codes spelled exactly as the chart check spells them.

### Key Entities

- **Ignored-mark entry**: code, lines (sorted, unique), count, count unit (`notes` or `controls`); one per code per song.
- **Song record**: the existing record.json, events.jsonl and post.json; post.json's "remarks" list (and a rebuild
  event's "remarks") gains the entries.
- **Run summary**: the run folder's song list and the factory command's `note <code>: ...` lines; gains per-song remark lines and
  a per-code total.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of at least 5 made-up mock songs, each with a different one of the codes in FR-001, the record
  and the summary name the song, the code and the exact count the test chart was written to produce (5 of 5), and no entry holds more than code, lines,
  count and unit.
- **SC-002**: The planted fault "entry not written" and the planted fault "summary drops the entry" each make the test
  fail (2 of 2).
- **SC-003**: For a mock song with a remark and its twin without, the song's state and the run's counts are equal
  (0 differences), and no send happens in either (mock only).
- **SC-004**: For at least 3 mock songs without remarks, post.json and the events carry no "remarks" field and no new
  event, and the song's state, reasons and the run's counts equal those of its twin with a remark (3 of 3); no byte
  comparison with the base revision is made.
- **SC-005**: Every song folder in the repository's factory test fixtures checks clean after the change (0 new flags).

## Assumptions

- Base is the joint factory tip 35f57f9111 (agent acd7d6cb6add149d6); its changes in the factory and chart code are
  the starting point.
- The run's summary is the existing listing (see Clarifications); MG-4253 in that base shows the pattern this
  feature follows for its drum-row remarks.
- Counts come from the chart check of the filed chart (the same check midi-export runs); no new chart reading.
- No provider and no live run: tests use small made-up charts and mock songs only, never real song names or run
  folders.
- The record schema version is not raised: the "remarks" list already exists and is optional.
- Notes (`chart.note.*`) are out of scope (see Edge Cases).
