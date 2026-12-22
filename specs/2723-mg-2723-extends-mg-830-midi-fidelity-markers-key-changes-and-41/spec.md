# Feature Specification: MG-2723 plan fields survive MIDI, and AI and licence marks read back

**Feature Branch**: `feat/r7-g091-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2723 (extends passed MG-830 MIDI fidelity, part 2 of 2; source R8-450). AC-1 plan fields (chord map, motifs, energy/tension, track roles) survive MIDI export and re-import without defaulting; AC-2 exported MIDI and MusicXML carry provenance, AI involvement and licence marks; AC-3 MIDI export carries an AI-involvement mark; AC-4 in text or copyright meta events; AC-5 machine-readably (EU AI Act Art. 50). Tests backlog.r8_450.ac01..ac05."

## Clarifications

### Session 2026-12-22

- Q: Which written files carry plan marks? → A: the whole-song file of each route: full_composition.mid of the export package and song.mid of the production MIDI export; per-track files and stems do not.
- Q: Which imports read plan marks? → A: every MIDI import (the same reader that reads song marks), so a file without plan marks reads as before everywhere.
- Q: How many warnings does a bad plan mark give? → A: one import.plan_mark_ignored per mark left out, with its track and tick.
- Q: Are song marks needed for plan marks? → A: no; they are separate options; the round-trip test turns both on because chords and roles come from song marks.

## Scope split with MG-2722

MG-2722 (part 1) and MG-2723 (part 2) both extend MG-830 and stay apart. MG-2723 owns the plan fields in a MIDI file and
the provenance, AI-involvement and licence marks. MG-2722 owns the lock guard by event identity, unresolved note matches
in the merge report, the DAW display comparison, trusting key events on import and the export report of every MIDI
surface. Neither redoes the other's work.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song's plan comes back from its own MIDI file (Priority: P1)

A musician exports a song as MIDI with plan marks on, edits it elsewhere, and imports the file again. The sections come
back with their type, energy and tension; the motifs come back with their degrees, lengths and origin; the notes that
were made from a motif name it again; chords and track roles come back as they already do with song marks (MG-1527,
MG-1532). Nothing falls back to a default.

**Why this priority**: AC-1; without it every round trip through MIDI loses the plan the generators and critics use.

**Independent Test**: Export a planted song (two sections with energy 0.2 and 0.9, tension 0.3 and 0.8, one motif used
by four notes, chords, roles) with plan marks and song marks, import it, compare.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** it is exported with plan marks and song marks and imported again, **Then** each
   section has its type, bars, energy and tension; the motif has its id, degrees, durations and provenance; the four
   notes carry its id; the chords and the track roles are those of the song.
2. **Given** the same song exported without plan marks (MG-830 behaviour), **When** imported, **Then** energy and
   tension are back at the default 0.5 and no motif is known: the planted failure the test tells apart.
3. **Given** any file without plan marks, **When** imported, **Then** the result is the same as before this feature.
4. **Given** a damaged plan mark (not valid, or a value out of range), **When** imported, **Then** it is left out with
   the warning import.plan_mark_ignored and the rest of the import is unchanged.

---

### User Story 2 - AI involvement and licence can be read back by a program (Priority: P2)

A distributor's tool or the person checks an exported MIDI file or score for AI involvement and licence. The marks the
product already writes (MG-1225 AI provenance mark in a text event, MG-2120 licence in the copyright event, and both in
the score's identification) are read back by the product into fields: involvement, models, roles, app, revision,
licence.

**Why this priority**: AC-2..AC-5; marking must be machine-readable, not only present.

**Independent Test**: Export a planted song with a mark and a licence as MIDI and as MusicXML; read both back.

**Acceptance Scenarios**:

1. **Given** a mark (models "model-a" and "model-b", role "composer", revision "r7") and the licence "CC BY 4.0",
   **When** the song is written as MIDI, **Then** the first track holds the mark as a text event and the licence as the
   copyright event at tick 0, and reading the file back gives involvement "AI-assisted", both models, the role, the app,
   the revision and the licence.
2. **Given** the same song written as MusicXML, **When** read back, **Then** the score gives the same fields.
3. **Given** no mark and no licence (the default), **When** written and read back, **Then** the reader says nothing is
   marked (planted failure: an export without the mark fails the ask).

### Edge Cases

- A motif note whose note was moved in another program no longer matches its pitch and tick: it is left without a motif
  id and counted in the warning import.plan_mark_ignored (not guessed).
- Two notes with the same pitch and start on one track both take the motif id.
- A section mark at a bar where import found no marker creates the section from the mark.
- A licence that holds ';' is written with ',' (MG-2120); the reader gives it as written.
- A file with a text event that merely starts with "MidiGenesis" but is not the mark is not read as a mark.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Export MUST offer opt-in plan marks (off by default): on `midigenesis export` and `midigenesis midi-export`
  as `--plan-marks`. Without them every written file keeps its bytes.
- **FR-002**: With plan marks the whole-song file (full_composition.mid, song.mid) MUST carry: one "mg:section" text event per section at its start (type,
  label, bars, energy, tension), one "mg:motif" text event per motif at tick 0 of the first track (id, degrees,
  durations, provenance) and one "mg:motif_note" text event per note with a motif id, at its start on its part track
  (pitch, motif id).
- **FR-003**: Import MUST read plan marks back into the sections (matched by start bar, created when missing), the
  motifs and the notes' motif ids; a mark that cannot be used is left out with import.plan_mark_ignored. A file without
  plan marks MUST import exactly as before. Valid values: energy and tension 0..1, bars 1..1024, pitch 0..127, durations
  above 0, type, label, motif id 1..64 characters (label and type may be empty), provenance up to 256 characters. A section
  mark matches the section that starts at its bar; a motif-note mark matches every note with that start and pitch in the
  parts read from its file track.
- **FR-004**: A Qt-free reader MUST give the AI provenance and licence of a MIDI file: involvement, models, roles, app,
  revision (from the MG-1225 text event) and licence (from the copyright event at tick 0); nothing when the file is not
  marked. A licence without a mark is still given, with marked false and no involvement.
- **FR-005**: The same reader MUST work on a MusicXML score (the midigenesis-ai-provenance field and <rights>).
- **FR-006**: Tests backlog.r8_450.ac01..ac05 MUST prove FR-001..FR-005 and the existing marks of MG-1225/MG-2120
  (MIDI text and copyright events, MusicXML identification), each with a planted failure.
- **FR-007**: No provider call, no network, synthetic and planted fixtures only; the core stays Qt-free.

### Key Entities

- **Plan marks**: section marks, motif marks, motif-note marks.
- **Read provenance**: involvement, models, roles, app, revision, licence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted song, 100% of section energies and tensions, motifs and motif notes match after the round
  trip with plan marks; without them energy and tension are 0.5 (planted contrast).
- **SC-002**: The reader returns all six fields for the planted marked MIDI file and MusicXML score, and nothing for the
  unmarked ones.
- **SC-003**: Existing goldens (MIDI export, song marks, AI mark and licence tests) are unchanged.

## Assumptions

- Chords and track roles already survive through song marks (MG-1527, MG-1532); this feature proves it with them on.
- The text of the AI mark is that of MG-1225; this feature does not change it.
- "Machine-readable" means a program can read the fields back without guessing; the product's own reader proves it.
