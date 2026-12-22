# Feature Specification: MusicXML export, part 1 of 2 (extends MG-102)

**Feature Branch**: `feat/r7-g032-export` (spec folder `specs/2319-mg-2319-extends-mg-102-musicxml-export-part-1-of-2`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger row MG-2319 (rule-8 addition to the passed MG-102; source R8-046; group R7-G032, started under owner
decisions 311 and 323). AC-1 show interchange check level @ export_report.json; AC-2 keep performed timing beside inferred
notation @ imported-take; AC-3 keep expression text through notation export @ score.musicxml; AC-4 import edited studio
musicxml song @ song-revision; AC-5 MusicXML export writes percussion, later tempos and keys, duplicate pitches and
per-note chord durations. Tests backlog.r8_046.ac01..ac05; each fails when MG-102 behaviour is reverted to its passed state.

## Current state (found in the code before this feature)

- The score export already writes percussion parts (MG-1269), tempo changes after the start and later key changes
  (research mismatch item 10), doubled pitches and chord members of different lengths as further voices (MG-1267/MG-1268)
  and dynamics marks (MG-1266). AC-5 is therefore a proof of existing behaviour, held by one named test.
- Onsets off the 1/32 grid are moved to the grid and listed as a microtiming change; the performed onset is lost.
- The legato articulation is not written and is listed as dropped.
- The export report (MG-648) holds a MusicXML structure block (checked, issues) but does not say how far the score was
  checked for interchange.
- `ws reimport` (MG-1392) brings an edited MIDI file back as the next song version; an edited score cannot come back.

## Clarifications

### Session 2026-12-21

- Q: Where in the score is a performed offset written, so other notation programs can play it? → A: As the standard
  MusicXML performance attribute `attack` of the written note, in divisions (ticks), on the first written piece only.
- Q: When is a note "off its written place"? → A: When its performed onset differs from the onset of the 1/32 group it is
  written in; each note of a chord gets its own offset (0 is not written).
- Q: Does the read-back check fail when the score lost something (for example velocities)? → A: No. The read-back passes
  when the score is read without error; its losses are counted and listed, not treated as a failed check.
- Q: Which score files does `ws reimport` take? → A: Files ending in `.musicxml` or `.xml` (any letter case); a compressed
  `.mxl` score is refused with `ws.import.read` like any unreadable score.
- Q: What is the "same music" test for a score reimport? → A: The current version's own score, read back by the same
  reader, compared with the imported score as the MIDI path does (ids, title and order at one tick do not count).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how far the score was checked (Priority: P1)

A musician exports a song and opens the export report. It says, in one place, which interchange checks the score passed:
none (no score written), the structure check, or the structure check and a read-back of the score by the product's own
score reader, with the number of notes kept and the losses found. It says plainly that the product does not validate
against the MusicXML schema itself.

**Why this priority**: the musician decides whether to trust a score in another program from this report.

**Independent Test**: export a planted song with the score; the report names level `read_back`, both checks with their
results, and `schema` as not checked by the product. Export without the score: level `none`.

**Acceptance Scenarios**:

1. **Given** a song with notes, **When** it is exported with the score, **Then** the report's interchange block names the
   level `read_back`, the structure check with its issue count, and the read-back with notes, kept notes and loss count.
2. **Given** an export without the score, **When** the report is written, **Then** the interchange level is `none` and no
   check is listed as passed.
3. **Given** a score whose structure check finds an issue, **When** the report is written, **Then** the level is not
   `read_back` (it stops at the last check passed) and the issue is listed.

---

### User Story 2 - Performed timing kept beside the notation (Priority: P1)

A take played by hand has onsets slightly before or after the beat. The score shows the notes on the grid (the inferred
notation) and keeps, beside each such note, how far the performance was from the written place. When the score is read
back (imported as a take), the notes start where they were played.

**Why this priority**: a score round trip must not flatten a performance.

**Independent Test**: export a planted take with off-grid onsets; each off-grid note carries its performed offset; read
the score back: every onset equals the performed onset.

**Acceptance Scenarios**:

1. **Given** a note played 7 ticks after the beat, **When** the score is written, **Then** the note is notated on the beat
   and carries a performed offset of +7 ticks.
2. **Given** that score, **When** it is read back, **Then** the note starts 7 ticks after the beat.
3. **Given** a note on the grid, **When** the score is written, **Then** no offset is written (scores of on-grid songs keep
   their bytes).

---

### User Story 3 - Expression text kept in the score (Priority: P2)

A phrase marked legato shows the word "legato" above its first note in the score, instead of the marking being dropped.

**Why this priority**: a performer reading the score needs the playing instruction.

**Independent Test**: export a planted song with a legato run; the score holds the text "legato" once at the start of
the run; the export report no longer lists legato as dropped.

**Acceptance Scenarios**:

1. **Given** three legato notes in a row followed by a normal note, **When** the score is written, **Then** "legato" is
   written once, at the first of the three notes.
2. **Given** two separate legato runs, **When** the score is written, **Then** "legato" is written at the start of each.
3. **Given** a song without legato, **When** the score is written, **Then** no such text is written.

---

### User Story 4 - Bring an edited score back as a new version (Priority: P2)

A musician exports the score, edits it in a notation program, and imports it back into the song. It becomes the next
version of the song on the chosen branch; the version before stays in the history; what the score could not carry is
listed.

**Why this priority**: notation editing becomes a round trip like the DAW round trip for MIDI.

**Independent Test**: create a song, export its score, change one note in the score, reimport it: a new version exists
with the changed note, the earlier version is unchanged, the reason names the score file.

**Acceptance Scenarios**:

1. **Given** a song and an edited score of it, **When** the score is reimported, **Then** a new version is stored by the
   author `import` with the reason `import musicxml <file name>` and the edited note.
2. **Given** a score with the same music as the current version, **When** it is reimported, **Then** it is refused with
   `ws.reimport.unchanged` and nothing is stored.
3. **Given** a song with a lock, **When** a score is reimported, **Then** it is refused with `ws.reimport.locked`.
4. **Given** an unreadable score, **When** it is reimported, **Then** it is refused with `ws.import.read` and nothing is
   stored.

---

### User Story 5 - Proof of what the score already writes (Priority: P3)

One test holds the existing behaviour: percussion parts, a later tempo and a later key, a doubled pitch and chord members
of different lengths are all in the score.

**Independent Test**: export one planted song holding all four; the score holds each.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** the score is written, **Then** it holds unpitched notes in a percussion part, a
   tempo change, a later key, two voices for the doubled pitch and per-member lengths.

### Edge Cases

- A performed offset on a note that is also tied across a bar: the offset goes only on the first written piece.
- A note pulled back to the grid at the start of the song (offset negative at tick 0) keeps its negative offset.
- A legato note that continues across a bar line: the text is written once, at its start.
- A reimported score holding fewer parts than the song: the missing parts are named, as for MIDI.
- A reimported file path inside the song's folder: refused, as for MIDI.
- The MIDI files of the bundle are never changed by this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The export report MUST hold an `interchange` block with `level` (`none`, `structure` or `read_back`), the
  checks run (`structure`: issues; `read_back`: notes, kept, losses) and `schema` stated as not checked by the product.
- **FR-002**: The level MUST be the last check passed in the order structure, then read-back; a failed check stops it.
  The read-back passes when the score is read without error; its losses are counted, not failed.
- **FR-003**: The score MUST write, for each note whose performed onset differs from the onset of its 1/32 group, the
  performed offset in ticks as the note's `attack` attribute on its first written piece; notes on their written place carry none.
- **FR-004**: The score reader MUST apply a written performed offset, so a read-back note starts at its performed onset.
- **FR-005**: The microtiming item of the export report MUST stay listed (the notation still moves the note) and MUST say
  that the performed onsets are kept as offsets.
- **FR-006**: The score MUST write the text "legato" at the start of each run of legato onsets in a part (a run: consecutive
  onsets of the part's first voice whose marking is legato; a non-legato onset ends it); legato MUST no
  longer be listed as dropped or unsupported.
- **FR-007**: `ws reimport DIR FILE` MUST accept a score file (`.musicxml`, `.xml`, any letter case; `.mxl` refused) and store it as the next version of the
  branch with the author `import` and the reason `import musicxml <file name>`, listing what the score did not carry.
- **FR-008**: A score reimport MUST refuse, storing nothing, a song with a lock (`ws.reimport.locked`), a score with the
  same music as the current version's own score read back (`ws.reimport.unchanged`) and an unreadable score (`ws.import.read`).
- **FR-009**: The MIDI files of every export MUST stay byte-identical to their state before this feature.
- **FR-010**: Every score written MUST stay valid against the vendored MusicXML 4.0 schema.
- **FR-011**: Tests `backlog.r8_046.ac01` .. `backlog.r8_046.ac05` MUST hold AC-1..AC-5 and each MUST fail when the behaviour
  it holds is reverted (planted fault).

### Key Entities

- **Interchange block**: level, list of checks with their results, schema statement.
- **Performed offset**: per written note, ticks between the written onset and the performed onset.
- **Score reimport**: the new version, the version before, the source file name and hash, what was not carried.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of exports with a score name an interchange level; 0 exports without a score claim a passed check.
- **SC-002**: On the planted take, 100% of off-grid onsets are read back at their performed tick (0 ticks apart).
- **SC-003**: On the planted legato song, the legato text appears exactly once per run and 0 legato items are dropped.
- **SC-004**: An edited score comes back as exactly one new version; the version before is unchanged (same hash).
- **SC-005**: 0 bytes of any MIDI export change; every planted score validates against the schema with 0 errors.

## Assumptions

- Schema validation stays a development check (the vendored schema with the test validator); the product states it does
  not run it.
- Performed release (note ends) stays on the 1/32 grid as today; only onsets get an offset (a later id may add ends).
- The first-import path (`ws import`) is not changed; only `ws reimport` gains scores.
- Section labels are not written as text in this feature (they are form names, not playing instructions).
- Golden scores that hold off-grid onsets or legato change; each is named with its old and new hash in the report.
