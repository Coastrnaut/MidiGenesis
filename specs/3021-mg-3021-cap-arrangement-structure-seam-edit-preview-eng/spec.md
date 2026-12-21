# Feature Specification: MG-3021 Seam edit preview: untouched, tension-only, texture-only and combined takes

**Feature Branch**: `feat/g-runs-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3021 New capability arrangement-structure: seam-edit-preview (eng). AC-1: tension-only,
texture-only and combined variants auditioned; oracle: pass when it holds; planted run where it does not (test must
reject) [pending_amend CX012-0246]."

**Source** (full review CX012-0246, reader row on the C17 literature screening): for a multitrack section seam, compare a
tension-only, a texture-only and a combined edit with the untouched take; check the harmonic arrival.

**What exists**: MG-249 transition strategies generate new transition material; MG-766 shapes the last bar of an engine
cell (pickup approach for pitched roles, fill ramp for drums) inside the MGL compiler. Neither lets a musician take an
existing multitrack song, pick one seam between two sections, and hear the same bar before it edited in only one
dimension at a time next to the untouched bar. This feature adds that preview: four takes of one seam, written so that
they play over the same window with the same instruments and levels, and a report of exactly what each take changed.

## Clarifications

### Session 2026-12-21

Autonomous run (group-agent rules): documented reversible defaults, no owner questions.

- Q: Does this feature add a studio panel with audition buttons? → A: No; it adds the preview (Qt-free) and a command
  that writes audition-ready files. A studio panel that plays the four takes through the A/B audition of MG-500 is a
  proposed follow-up id (it needs IA catalogue entries and a keyboard route), listed in the report.
- Q: What counts as a drum track? → A: A track whose role is Drums or Percussion, or whose channel is the GM drum
  channel (10, index 9).
- Q: How long is a bar, a beat and an eighth note at the seam? → A: From the song's time map at the window start (bar
  length and beat length of the meter in force there); an eighth note is half a beat of a quarter-note meter and half
  the beat unit otherwise.
- Q: What is the command called? → A: `midigenesis seam-preview --seam N [--bars B] --out DIR FILE.mid|FILE.mgproj`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare four takes of one seam (Priority: P1)

A musician has a song with a verse followed by a chorus and the move into the chorus feels flat. They ask for a seam
preview at seam 1 (between section 1 and section 2). They get four takes: untouched, tension-only (the harmonic
approach into the chorus changes; nothing else), texture-only (the density and dynamics of the last bar change; no
pitch changes), and combined (both). Each take is ready to play over the same window (one bar before the seam to one
bar after it), so switching between them compares only the edit.

**Why this priority**: it is the whole ask.

**Independent Test**: on a planted four-track song with two sections, build the preview for seam 1 and read the takes
and the report.

**Acceptance Scenarios**:

1. **Given** a song with two sections and pitched and drum tracks, **When** the preview is built for seam 1, **Then**
   there are exactly four takes in the order untouched, tension, texture, combined, all with the same audition window
   and the same track settings (name, channel, program, mute, solo, controls) as the song.
2. **Given** the tension-only take, **Then** it changes only the pitch and length of notes that start in the bar before
   the seam, on unlocked pitched tracks; no note is added or removed, no onset or velocity changes.
3. **Given** the texture-only take, **Then** no existing note changes pitch, onset or length; velocities in the bar
   before the seam rise toward the seam and are never lowered, and drum tracks may gain fill notes in the last beat
   before the seam.
4. **Given** the combined take, **Then** its changes are exactly the tension changes followed by the texture changes.
5. **Given** the untouched take, **Then** it is byte-equal to the song.
6. **Given** each pitched track changed by the tension take, **Then** the report names its harmonic arrival: the
   arrival root at the seam and the approach note (pitch class one semitone below the root, or a whole tone above).
7. **Given** a planted preview where the tension take also changed a velocity, or the texture take changed a pitch,
   or two takes have different audition windows, **When** the checker reads it, **Then** it is refused, naming the take
   and the rule.

### User Story 2 - Audition the takes from the command line (Priority: P2)

The musician runs one command on a song file and a seam number and gets, in a folder they name, the four takes as
whole-song MIDI files and as audition MIDI files cut to the shared window, plus a report.

**Independent Test**: run the command on the planted song; read the folder.

**Acceptance Scenarios**:

1. **Given** a song file and `--seam 1`, **When** the command runs, **Then** the folder holds 8 MIDI files (4 whole, 4
   audition) and `seam-preview.json`; exit 0.
2. **Given** a seam number outside the song (0, or not less than the section count), **Then** the command exits 2 and
   writes nothing.
3. **Given** an output folder that already exists and is not empty, **Then** the command refuses (exit 3) and writes
   nothing; nothing is ever overwritten.

### Edge Cases

- Section before the seam locked, or a section region lock over the window: the preview is refused (`seam.locked`).
  A locked track, a track under a notes region lock that reaches into the window, and a locked note are left unchanged
  in every take; such tracks are listed as locked in the report.
- A track with no note in the bar before the seam: unchanged in the tension take; the texture take may still add drum
  fill notes to an empty drum bar.
- A song with fewer than two sections: refused (`seam.no_seam`).
- A take whose edit changes nothing (for example no pitched track): still written, its counts are zero, and the report
  says "no change".
- Velocity already 127: stays 127 (never lowered, never above 127).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preview MUST take a song and a seam number n (1 ≤ n < number of sections; the seam is the start of
  section n + 1) and an edit window of 1 to 4 bars before the seam (default 1).
- **FR-002**: The preview MUST produce exactly four takes in this order: untouched, tension, texture, combined.
- **FR-003**: Tension rule: on every unlocked track whose role is not drums or percussion and whose channel is not the
  drum channel, the last note starting in the window (greatest start, ties the higher pitch) moves to the nearest pitch
  (ties the lower) within 6 semitones whose pitch class is one semitone below the arrival root or two semitones above
  it, and is held to end exactly at the seam. The arrival root is the root of the chord sounding at the seam, else the
  key tonic. Nothing else changes.
- **FR-004**: Texture rule: on every unlocked track, each note starting in the window gets velocity
  min(127, max(v, round(v × (1 + 0.25 × (start − window start) / window length)))); on unlocked drum tracks, one fill
  note (pitch 38, velocity 100, an eighth note long) is added at each eighth-note position of the last beat before the
  seam where no drum note of that track starts. No existing note changes pitch, onset or length.
- **FR-005**: The combined take MUST equal the texture rule applied to the tension take.
- **FR-006**: Every take MUST keep all track settings, sections, chords, key and tempo of the song; only notes inside
  the window may differ.
- **FR-007**: The audition window MUST be the same for all four takes: from one bar before the window start (or the
  song start) to one bar after the seam (or the song end).
- **FR-008**: The report MUST give, per take, counts of changed pitches, lengths, velocities, onsets, added and removed
  notes, per track and in total, and per tension-changed track the arrival root and the approach note.
- **FR-009**: A checker MUST accept a real preview and refuse a planted one in which any take breaks FR-002..FR-007,
  naming the take and the rule.
- **FR-010**: A command MUST write the four takes as whole-song MIDI and as audition MIDI cut to the window, plus the
  report (schema `midigenesis.seam_preview/1`), into a new or empty folder; it never overwrites a file and is offline.

### Key Entities

- **Seam**: the boundary between section n and n + 1, at a tick.
- **Take**: one version of the song (untouched, tension, texture, combined) and its change counts.
- **Audition window**: the shared tick range each take is played over.
- **Arrival**: per changed pitched track, the arrival root and the approach note.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted song, 4 of 4 takes are produced and the checker accepts them.
- **SC-002**: The planted faults (tension changes a velocity; texture changes a pitch; audition windows differ; combined
  differs from texture-over-tension; untouched differs from the song) are each refused: 5 of 5.
- **SC-003**: The command writes 9 files for the planted song and refuses a bad seam and a non-empty folder.
- **SC-004**: The same song and seam give byte-identical files on every run.

## Assumptions

- "Auditioned" means each take is written ready to play over the shared window with identical settings, as MG-500's
  A/B rule asks; no listening claim is made and no audio is rendered by this feature. Perceived fit is judged by the
  person.
- Whether template reuse masks a bad transition (the source's last question) is not measured here; it needs a listening
  or research study and is left to research.
- The preview is read-only: it never writes the song or the workspace; the person imports a take if they want it.
- Offline: no provider, no model.
- No held-out seam measure is read or optimised (the seam metrics of MG-756 are not used).
