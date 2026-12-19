# Feature Specification: chart-import keeps section markers, song title and track names; no trailing empty bar

**Feature Branch**: `feat/mg-3728-import-fidelity`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3729 (owner decision 305; predecessor MG-3714). Music's test-drive of build-proto-f720663c14
(BRIEF-chart-import.md 41c24de5, items 2-4) and research proposals P9-P11 (proposals-20261219.md), kept in
MidiGenesis-tmp.

## Background

The MG-3714 importer drops a song's structure and names. Every import is one section "Part 1" (or "Part k" when the
song is long); marker events, which carry the section names (Intro, Pocket, Vamp A, ...), are counted as
`chart.import.text_dropped`. The SONG title is "Imported MIDI" although track 0 holds the title, and every track name
is counted as `chart.import.track_names_dropped`. On one song the import also counted a trailing empty bar, so
`midi-export` warned "no notes start in bar 75". Without sections, `chart-extract --section`, per-section families
(MG-3717) and section-level edits do not work on imported songs.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Can an explicit title still be given by a caller? → A: yes; a caller that sets a title (the core option) keeps it.
  The CLI and the MCP tool set none, so they take the track-0 name (FR-007).
- Q: Does the relaxed last-section rule (FR-012) change hand-written charts? → A: no; it applies only to charts with
  MAP lines, which only the importer writes. Every other chart keeps "TAKE exceeds section".
- Q: Are lane names kept for same-pitch overlap lanes too? → A: no; only the part's primary lane carries `name=`, so
  each source name appears once; overlap lanes keep the dialect names.
- Q: Does the MCP tool follow the same rules? → A: yes, it calls the same core importer (parity stays exact).

### Session 2026-12-19 (b) (Music's test-drive of build-proto-509066242b; owner-relayed acceptance)

- Q: Where does a section start when a sounding note (a bass anticipation, a ringing chord) crosses the marker's bar
  line, and may a marker ever be dropped? → A: exactly at the marker's bar, with the marker's name. The crossing note
  stays in the earlier section and is counted (`chart.import.notes_cross_section`, as chart-extract
  `--boundary-policy preserve` keeps such notes). Only an off-grid marker moves, to the nearest bar line, reported per
  marker (`marker_moved`). No marker is dropped: the bars cover every marker; two or more markers on one bar line are
  the only merge (the first keeps the bar and name; each other is the loss `chart.import.markers_merged`). The round
  trip stays note-exact. Lesson: on 0 of 8 real songs did SECTION (name, start bar) equal the markers, because starts
  moved to free bar lines and markers were dropped.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Markers become sections (Priority: P1)

Music imports a song with marker events at section starts. The chart has one SECTION per marker, named after it and
starting at the marker's bar, so section tools work on the imported song.

**Independent Test**: a planted file with 3 markers on bar lines imports as 3 SECTIONs at the marker bars, with the
marker names, and no `chart.import.text_dropped` loss for them.

**Acceptance Scenarios**:

1. **Given** a planted file with markers "Intro" at bar 1, "Verse" at bar 3 and "Out" at bar 6, **When** it is
   imported, **Then** the chart has SECTION "Intro" bars=2, "Verse" bars=3, "Out" covering the rest, and the report has
   no `text_dropped` loss.
2. **Given** a planted file with 10 markers on bar lines, **When** imported, **Then** it has 10 SECTIONs with the same
   names and start bars, and the exported MIDI has the same 10 markers at the same ticks.
3. **Given** a file without markers, **When** imported, **Then** the sections are as before ("Part 1", ...) and the
   report lists the diagnostic `chart.import.no_markers`.
4. **Given** a planted file with 10 markers on bar lines whose bass anticipates the downbeat at every section start
   (a note starting before the marker's bar line and sounding across it), **When** imported, **Then** the SECTION
   names and start bars equal the 10 markers exactly, every anticipation note is in the earlier section's TAKE, the
   report counts them in `chart.import.notes_cross_section`, lists no `marker_moved` and no `markers_merged`, and the
   round trip is note-exact.
5. **Given** a marker half a beat after a bar line and two markers on one bar line, **When** imported, **Then** the
   first starts a section at the nearest bar line with `marker_moved` reported, and the pair gives one section named
   after the first with one `chart.import.markers_merged` loss.

### User Story 2 - The title is kept (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a planted format 1 file whose track 0 is named "Planted Title", **When** imported, **Then** the chart's
   SONG line is `SONG "Planted Title"` and the export's track 0 name is "Planted Title".
2. **Given** a file whose track 0 has no name, **When** imported, **Then** SONG is "Imported MIDI" and the report lists
   `chart.import.no_title`.

### User Story 3 - Track names round-trip (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a planted file whose note tracks are named "Lead Vox" and "17 Trumpet", **When** imported in funk and
   exported, **Then** the exported tracks holding those notes are named "Lead Vox" and "17 Trumpet", and the report has
   no `track_names_dropped` loss for them.
2. **Given** a factory file whose track names equal the dialect's lane names, **When** imported, **Then** no LANE line
   carries a name (the export writes those names already).

### User Story 4 - No trailing empty bar (Priority: P3)

**Acceptance Scenarios**:

1. **Given** a planted file whose last note starts in bar 4, ends 1 tick after the bar 4/5 line, and whose end of track
   lies in bar 6, **When** imported and exported, **Then** the chart has 4 bars and the export prints no "no notes start
   in bar" warning, with every note's duration kept.
2. **Given** a time signature event exactly at the last bar line, **When** imported, **Then** no bar is added for it
   and the event is kept.

### Edge Cases

- A marker off a bar line moves to the nearest bar line (earlier on a tie; the earlier line when the later one would
  be the song end), with the diagnostic `chart.import.marker_moved` counted per moved marker.
- A marker whose bar line is crossed by a sounding note: its section still starts at that bar; the note stays in the
  earlier section's TAKE and is counted in `chart.import.notes_cross_section`.
- Two or more markers on one bar line: the first in (tick, track, file) order keeps the bar and its name; each other
  is counted in the loss `chart.import.markers_merged`.
- A marker at or after the last note's bar: the bars are extended so the marker has its own bar (it is never dropped).
- Bars before the first marker form a section "Part 1".
- A marker segment over 200 bars, or with over 4096 notes in one lane, splits into "Name", "Name 2", "Name 3".
- An empty marker name: the section is named "Part k" (k its position).
- Double quotes and line breaks are removed from names and titles, and text the chart reader would take as a comment
  start is defused (";" becomes ",", "//" becomes "/", a "#" before a space is removed); a name longer than 200 bytes
  is cut to 200 at a character boundary.
- A track with two names: the first counts; the others are `track_names_dropped`.
- A named track with no notes: its name is kept only when it equals the dialect name of a lane without notes (the
  export writes that track); otherwise it is `track_names_dropped`.
- A note that rings more than four quarter notes past the last bar line keeps the extra bars, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Marker events (FF06) on any track are section starts, ordered by tick then track then file order.
- **FR-002**: A marker on a bar line starts its section at exactly that bar. Only a marker off the bar grid moves, to
  the nearest bar line (earlier on a tie; the earlier line when the later one would be the song end); each moved
  marker counts `chart.import.marker_moved`. The bars are extended to cover every marker's tick, so no marker is
  dropped.
- **FR-003**: A section start never moves because a note sounds across its bar line: the note stays in the earlier
  section's TAKE and each such note counts the diagnostic `chart.import.notes_cross_section`. Two or more markers on
  one bar line are the only merge: the first in (tick, track, file) order keeps the bar and its name and each other
  counts the loss `chart.import.markers_merged`. Splits of over-long segments (FR-004) still cut only at bar lines no
  note crosses (MG-3714 rule, `no_section_cut` unchanged).
- **FR-004**: Each section is named after its marker; bars before the first marker form "Part 1"; segments over the
  size limits split into "Name 2", "Name 3", ...
- **FR-005**: Without markers the sections are those of MG-3714 and the report lists `chart.import.no_markers`.
- **FR-006**: Markers are never counted as `chart.import.text_dropped`; other text events still are.
- **FR-007**: SONG is the first non-empty track name of track 0; without one it is "Imported MIDI" and the report
  lists `chart.import.no_title`. Double quotes and line breaks are removed, and the title is cut to 200 bytes.
- **FR-008**: CHART 3 LANE lines take an optional last option `name="TEXT"` (1 to 200 bytes, no double quote or line
  break) that sets the lane's exported track name. A chart without it exports byte-identically to before. It is
  refused before CHART 3 and when malformed, like the other LANE options.
- **FR-009**: The importer writes `name=` on a part's primary lane when the part's source track name is not empty and
  differs from the lane's dialect track name.
- **FR-010**: A track name is kept (not counted in `track_names_dropped`) when it is the title, when it names a lane
  through FR-009 or equals that lane's dialect name, or when its track has no notes and the name equals the dialect name
  of a lane with no notes. All other names, and every name after a track's first, are counted.
- **FR-011**: Bars cover every note's onset and every marker (FR-002). A note ending, or a tempo, time-signature or key event lying, at most four
  quarter notes (4 x PPQ ticks) after the last bar line needs no further bar; if any note or event lies later, bars cover all note ends
  and events as in MG-3714. A time signature exactly on the last bar line adds no bar.
- **FR-012**: In a chart with MAP lines, a TAKE note of any section may ring past its section's end (into later
  sections), and no TAKE note may end more than four quarter notes (4 x PPQ ticks) after the song's end; every other
  chart keeps the rule that a TAKE note ends inside its section.
- **FR-013**: The importer's self-check (notes per channel, programs, tempo, time-signature and key map) is unchanged.
- **FR-014**: The report lists the new codes in `diagnostics` (marker_moved, notes_cross_section, no_markers,
  no_title) and `losses` (markers_merged), and gives `sections` and `bars` as before. Reruns are byte-identical.

### Key Entities

- **Section start**: bar index, name, source (marker or none).
- **Lane name**: optional per lane, from the source track, written on the LANE line.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted 3-marker and 10-marker files, the SECTION count equals the marker count, with the same
  names and start bars, and 0 markers are counted as text_dropped.
- **SC-002**: The planted title is the SONG title; a file with no title gets `no_title`.
- **SC-003**: Every named note track's name is on the exported track holding its notes.
- **SC-004**: The planted end-of-track file imports with bars equal to the last onset's bar and exports with no
  empty-bar warning.
- **SC-005**: Every MG-3714 and MG-3728 planted case still round-trips; reruns are byte-identical.
- **SC-006**: Markers equal sections on planted songs with anticipations: in the planted 10-marker file whose bass
  anticipates every section start, SECTION (name, start bar) equals the markers for 10 of 10, every crossing note is
  counted in `notes_cross_section`, and the round trip is note-exact; a planted off-grid marker is moved to the nearest
  bar line and reported; two markers on one bar give one section and one `markers_merged` loss; 0 markers are dropped.

## Assumptions

- The chart export already writes each SECTION name as a marker at the section start, so markers round-trip.
- Real-song checks (funk 001: 10 markers, 10 SECTIONs, title and 27-28 track names; t06: no bar warning) are run by
  Music and research outside the committed tests, counts only. Tests use planted MIDI only.
- Marker, title and name losses in the MG-3720 fidelity re-run are reported beside the frozen definition ef73b4f7 as
  metadata, outside it; that report is MG-3720's, not this feature's.
- Out of scope: CHART scoring, locked rules, v4_target; lane choice (MG-3728).
