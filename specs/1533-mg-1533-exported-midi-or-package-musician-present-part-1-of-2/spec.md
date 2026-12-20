# Feature Specification: Controller ramps, export marks round trip and an honest export report (MG-1533)

**Feature Branch**: `feat/w1-export-owner`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-1533 AC-1..AC-7 (source CAP-0178, actor musician, artifact exported MIDI or package). AC-1: drawing a
controller ramp in the piano roll writes controller events that rise or fall monotonically at the chosen spacing, and saving
and reopening reads them back unchanged. AC-2: SMF and MusicXML exports carry marks for AI involvement, provenance and
licence, and re-import reads the same marks back. AC-3: when export drops a tempo field, the report lists the loss and
classes it as audible. AC-4: every element dropped from an SMF or MusicXML export is listed in the report, and an
independent reader of the written file confirms each listed drop and finds no unlisted one. AC-5: the studio's export
report view lists the same rewrites as export_report.json, item for item. AC-6: a successful export also reports the
register check's result with a one-line explanation beside the success message. AC-7: a chord whose top-voice accent is
lost in export is listed with its bar.

## Clarifications

### Session 2026-12-19

Answered with documented, reversible defaults (autonomous run).

- Q: Which grid gives the ramp's spacing when snap is off? → A: One beat, the spacing the lane already uses without snap.
- Q: How big must the velocity gap be for a "top-voice accent"? → A: At least 10 steps above the loudest other note of the
  chord (a smaller gap is ordinary voicing balance).
- Q: Which kinds are cosmetic? → A: key_change, chord_symbol and muted_track only; everything else, and any unknown kind,
  is audible.
- Q: Where is the studio's export report view? → A: The bundle export's status message: its tool tip and accessible
  description list every row (one per item), and the window keeps the rows for the last export.
- Q: Does the register check stop an export? → A: No; it is reported only, beside the success line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Draw an even controller ramp (Priority: P1)

A musician holds Shift and drags in a controller lane of the piano roll (for example CC 11, expression) to draw a ramp. The
ramp writes one controller event at every step of the chosen grid spacing from the start to the end of the drag, each value
on the straight line between the two ends, so the values only rise (or only fall). Saving the song and opening it again
gives the same events.

**Why this priority**: swells and fades are the most common hand-drawn controller shape; a ramp with gaps or a single jump
is audible as a step.

**Independent Test**: `backlog.cap_0178.ac01_controller_ramp_monotonic` draws ramps up and down over a planted lane with
a value change smaller than the number of steps, applies them as an expression edit, checks spacing and monotonicity, then
saves the song as a document and reads it back.

**Acceptance Scenarios**:

1. **Given** a CC 11 lane and a grid spacing of one sixteenth, **When** a ramp is drawn from 40 at bar 1 to 47 at bar 2,
   **Then** there is one event at every sixteenth from the start to the end (the last at the drag end), values never fall,
   and the first and last values are 40 and 47.
2. **Given** a falling ramp, **Then** values never rise.
3. **Given** the song with the ramp, **When** it is saved and reopened, **Then** the track's controller events are equal.

---

### User Story 2 - Marks survive the round trip (Priority: P1)

A musician exports with the AI provenance mark and a licence. Opening the exported MIDI file or the exported score again
shows the same AI mark and the same licence text.

**Why this priority**: a mark that the importer throws away cannot protect anyone downstream.

**Independent Test**: `backlog.cap_0178.ac02_ai_marks_round_trip` exports a bundle with a mark and a licence, imports
full_composition.mid and score.musicxml, and compares the read marks with the exported ones.

**Acceptance Scenarios**:

1. **Given** a bundle written with an AI provenance mark and a licence, **When** full_composition.mid is imported,
   **Then** the song's `ai_provenance` equals the mark text and `licence` equals the licence.
2. **Given** the same bundle, **When** score.musicxml is imported, **Then** the same two values are read back.

---

### User Story 3 - The export report says what is lost and whether it is heard (Priority: P1)

After an export the musician reads the report: every dropped or changed element of the MIDI files and the score is listed
with its place, and each is classed as audible (it changes what is heard when the file is played) or cosmetic (it changes
only notation or names). A dropped tempo is audible. A chord whose accented top voice loses its accent in the score is
listed with its bar.

**Why this priority**: a report that misses losses, or calls an audible loss cosmetic, leads people to ship a file that
sounds different.

**Independent Test**: `backlog.cap_0178.ac03_tempo_drop_classed_audible` exports a song whose tempo changes after the
last bar; `backlog.cap_0178.ac04_losses_confirmed_by_independent_reader` reads the written MIDI file and score with a
separate reader written only for the test and compares its findings with the report; `backlog.cap_0178.ac07_lost_top_voice_accent_listed`
exports a song with an accented top voice.

**Acceptance Scenarios**:

1. **Given** a tempo change after the last bar, **When** the song is exported, **Then** the report has a tempo_change item
   for score.musicxml with disposition dropped, and its class is audible.
2. **Given** a planted song with a same-key overlap, a modal key, controllers, a late tempo change, varied velocities and an
   accented chord top, **When** the independent reader reads full_composition.mid and score.musicxml, **Then** every report
   item of a kind it can check is confirmed in the written file, and every loss it finds is in the report.
3. **Given** a chord whose top note is at least 10 velocity steps louder than every other note of the chord and has no
   accent mark, **When** it is exported, **Then** the report lists a top_voice_accent item for score.musicxml with the
   chord's bar in its text.

---

### User Story 4 - The studio shows the same report (Priority: P2)

After a bundle export in the studio, the export report view lists one row per item of export_report.json, in the same
order, each row naming the file, kind, disposition, class, track, tick and detail (the fields of the JSON item).

**Independent Test**: `backlog.cap_0178.ac05_report_view_matches_json` exports a planted song, reads export_report.json
from disk and compares it with the rows the studio view shows.

**Acceptance Scenarios**:

1. **Given** a bundle export with N report items, **When** the view is built, **Then** it has N rows and row i holds
   item i's target, kind, disposition and detail.

---

### User Story 5 - Register check beside the success message (Priority: P2)

When an export succeeds, the musician also sees the register check: whether every pitched note lies inside its
instrument's range, in one line ("register check: pass - every pitched note is inside its instrument's range" or the
count of notes outside with the first one named).

**Independent Test**: `backlog.cap_0178.ac06_register_check_reported_on_export` runs `midigenesis export` on a song inside
its ranges and on one with a note outside, and checks the line printed beside the success line; the core line is checked
for both songs.

**Acceptance Scenarios**:

1. **Given** a song inside its ranges, **When** it is exported, **Then** the output has `register_check: pass - ...`.
2. **Given** a song with one bass note below the bass range, **Then** the output has `register_check: 1 note outside ... -
   first: ...` naming the track and the bar; the export still succeeds.

### Edge Cases

- A ramp whose two ends have the same tick writes one event (nothing to ramp); a ramp shorter than one grid step writes
  its two ends.
- A ramp on the sustain lane keeps the existing on/off behaviour (sustain is not ramped).
- An export with no AI mark and no licence imports with neither value (no empty entries).
- Drum tracks (channel 10 or role drums or percussion) are not range checked; a song without pitched notes passes.
- Chords on drum tracks are never accent items; a chord the score writes with an accent or marcato mark (the mark of its
  first note) keeps its accent in the score and is not listed. An accent on the top note alone is not written, so that
  chord is listed.
- A kind the classification does not know is classed audible (the safe side).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The piano roll controller lane MUST draw a ramp on Shift-drag: one point at every grid step from the start
  tick to the end tick (the end tick always included), values on the straight line rounded half away from zero, no point
  dropped for repeating a value, so the run is monotonic; pitch bend and pressure lanes ramp the same way, sustain keeps
  its on/off line.
- **FR-002**: A ramp MUST be submitted as one expression edit (one undo step) and MUST survive saving and reopening the song
  unchanged.
- **FR-003**: MusicXML import MUST read the score's `<rights>` into the song's licence, as SMF import already reads the
  copyright event; both imports MUST read the AI provenance mark.
- **FR-004**: Every export report item MUST have a class, audible or cosmetic, from its kind: cosmetic for key_change,
  chord_symbol and muted_track; audible for every other kind (tempo_change included); the class MUST be shown by the CLI
  (`export_drop_class: <kind>=<class>` per kind) and the studio view, and export_report.json MUST keep its bytes for songs
  that have no top_voice_accent item.
- **FR-005**: The MusicXML export MUST list a top_voice_accent item (target score.musicxml, disposition dropped, track,
  tick and pitch of the top note, detail naming the bar and the two velocities) for every chord (two or more notes of one
  non-drum track starting at the same tick) whose top note is at least 10 velocity steps above every other note of the
  chord, when the score writes the chord without an accent or marcato mark (the score writes a chord with the mark of its
  first note).
- **FR-006**: For a planted song covering same-key overlaps, key names, controllers, tempo, velocities and accents, the
  report MUST list every loss an independent reader finds in full_composition.mid and score.musicxml, and nothing it does
  not find.
- **FR-007**: The studio's export report view MUST show one row per export_report.json item in the same order (core rows
  function shared with the test), and the bundle export's status message MUST offer the rows (its tool tip and accessible
  description hold them).
- **FR-008**: A successful export (`midigenesis export`, the studio bundle export, the guided export) MUST report the
  register check as one line: pass, or the count of pitched notes outside their instrument range with the first one named
  (track, note, bar, range).

### Key Entities

- **Ramp**: lane, start and end tick and value, grid spacing; produces lane points.
- **Drop class**: audible or cosmetic, derived from an export report item's kind.
- **Report row**: one studio view line per export report item.
- **Register check**: pass flag, count outside, first note outside, one-line text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A planted ramp of 8 value steps over 16 grid steps writes 17 events with equal spacing and no reversal; the
  saved and reopened song holds the same 17 events.
- **SC-002**: Both written files give back the exact mark and licence text: 2 of 2 values in each of 2 files.
- **SC-003**: In the planted songs, 100% of report items of checkable kinds are confirmed by the independent reader and 0
  losses found by it are missing from the report; the tempo drop is classed audible; the accented chord is listed with its
  bar.
- **SC-004**: The studio view and export_report.json agree on 100% of items, in order.
- **SC-005**: The register line is present on 100% of successful exports in the test, with the right pass or count.
- **SC-006**: Existing bundles without accented chord tops keep every byte; existing golden reports pass unchanged.

## Assumptions

- The export report is the bundle's export_report.json (MG-648); the class is derived from the kind, so it is shown where
  the report is shown rather than stored, which keeps the file's bytes (version note: no schema change).
- top_voice_accent items do change export_report.json for songs that have such chords; this is the acceptance's own
  requirement (version note in the plan).
- The "chosen spacing" is the piano roll's snap grid (one beat when snap is off), the spacing the lane already draws with.
- "Saving and reopening" is the song document (composition JSON / project) round trip.
- The independent reader is test code written from the SMF and MusicXML formats, separate from the product readers; no
  download or third-party library.
- The register check uses the same instrument ranges as the hard gate (MG-618 instrument ranges by program or role).
