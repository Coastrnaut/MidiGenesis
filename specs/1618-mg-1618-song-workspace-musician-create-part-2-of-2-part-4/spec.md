# Feature Specification: MusicXML import never makes empty tracks

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1618 (AC-4, merged into CAP-0220 AC-4: no separate acceptance). Test `backlog.cap_0220.ac04_musicxml_import_round_trip`
(registered by MG-1603, passed) [fail: Import creates empty tracks with no notes].
**Source**: ledger MG-1618. Related: MG-1603 (MusicXML import, note F1 at least 0.99, ties joined).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Is a part that holds only control changes or directions (no notes) a track? → A: No: a track needs at least one note; directions in
  such a part are not read into a track (today's behaviour), and the left-out part is not reported as a loss
- Q: Should a new test name be added? → A: No: the ledger names the MG-1603 test; the new checks go into its `round_trip` mode
- Q: Is the person told that a rest-only part was left out? → A: Not in this feature (out of scope; the import's not-read list is
  unchanged)

### Session 2026-12-27

Repair of the outside reader's finding (gate 9, requirements-read.md), no question asked, FR-005 keeps its meaning.

- Q: What does "only new imports are checked" in FR-005 mean? → A: Only a score that is being imported is looked at for parts without notes;
  a stored song is never changed by it. User Story 1 scenario 4 and SC-004 check this.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every imported track has notes (Priority: P1)

A musician imports a MusicXML score. Some parts in a score hold only rests (a tacet part, or an empty staff another program wrote). The song
that comes in has one track per part that holds notes, and no track without notes, so the person never sees silent, empty lanes they did not
write.

**Why this priority**: empty tracks clutter the song and look like a failed import of a part.

**Independent Test**: the existing round-trip test also reads a two-part score whose second part holds only rests and finds exactly one
track, with notes; and every track of the round-tripped song has notes.

**Acceptance Scenarios**:

1. **Given** MidiGenesis's own export of a song with three tracks of notes and one track without notes, **When** it is imported, **Then**
   the song has three tracks and each has notes.
2. **Given** a two-part score whose second part holds only rests, **When** it is imported, **Then** the song has one track, with the first
   part's notes.
3. **Given** a score whose every part holds only rests, **When** it is imported, **Then** it is refused as a score with no notes, as today
   (`musicxml.no_notes`).
4. **Given** a stored song that holds a track without notes, **When** a MusicXML score is imported as another song, **Then** the stored song is
   unchanged and still has that track (FR-005).

### Edge Cases

- A part whose notes are all joined by ties into fewer notes still has notes and is kept.
- A rest-only part first, or between two parts with notes: the other parts keep the score's part order.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A MusicXML import MUST NOT produce a track without notes.
- **FR-002**: A part holding only rests MUST be left out, and the other parts MUST keep the score's part order.
- **FR-003**: A score with no notes in any part MUST still be refused with `musicxml.no_notes`.
- **FR-004**: The MG-1603 round-trip results (note F1 at least 0.99, ties joined) MUST stay as they are.
- **FR-005**: Only a MusicXML score that is being imported is looked at for parts without notes. A song that is already stored MUST NOT be
  changed by this feature, also when it holds a track without notes.

## Success Criteria *(mandatory)*

- **SC-001**: In the round-trip test, 0 imported tracks have no notes across both scores.
- **SC-002**: The planted fault (keeping a rest-only part) makes the test fail.
- **SC-003**: The other MusicXML tests (foreign, bad_files, limits, lint, losses) still pass.
- **SC-004**: An import changes 0 stored songs other than the one it is brought into, and that song's older versions stay as they are: a
  stored song with a track without notes is the same before and after.

## Assumptions

- Coverage only: today's import already leaves rest-only parts out and today's export already skips tracks without notes; the work adds the
  missing proof to the MG-1603 test mode, whose test name is the ledger's. If a new check fails on main, the product fix is part of this
  feature.
- Offline; no provider calls or spend; no metric registry rows; Qt-free.
