# Feature Specification: Copy, paste and duplicate keep a note's release velocity

**Feature Branch**: `feat/g17-replay-velocity`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5324: "Copy, paste and duplicate keep a note's release velocity." Acceptance: AC-1 a duplicate of a note with
release velocity 20 has 20; AC-2 copy then paste keeps it too, and the exported file carries it; AC-3 notes without one stay
without one.

## Background

The *release velocity* says how fast a key is let go. Some instruments use it. A note of an imported file keeps it through
edits, saving and export (MG-3556). A note without one is written with the usual 64.

**The fault**: the copy that a paste or a duplicate makes loses the value. A note that ended with 20 gets a copy that ends with
64. The original keeps its value.

MG-3556 said two things about this. Its requirement FR-003 names "copy" among the edits that keep the value. Its clarification
of 2026-12-18 says "a paste of new notes" gives none. Ruling 526 (lead, 2026-12-29): the value is kept, FR-003 counts, and the
clarification is corrected in this feature.

## Clarifications

### Session 2026-12-29

- Q: Which of the two statements of MG-3556 counts for a copied note? → A: FR-003, the value is kept (ruling 526). A note that is
  really new (drawn, generated, composed) still has none.
- Q: What is a "cut" in the piano roll? → A: Copy, then Delete, then paste; there is no separate cut command, and none is added.
- Q: What does copied content without the value give, for example from a caller that does not know it? → A: Notes without a
  release velocity. This is the usual end, not an error.
- Q: Is the value shown or told to the person? → A: No, as in MG-3556. No text changes.
- Q: What happens with a value outside 1 to 127, and not none, in an edit that adds notes? → A: The whole edit is refused with the
  existing code `pianoroll.create_out_of_range`, like a wrong velocity, and the song is unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A copied note ends like its original (Priority: P1)

A person opened a file whose notes have release velocities, and copies, pastes or duplicates some of them.

**Why this priority**: it is the fault.

**Independent Test**: duplicate a note with release velocity 20, and copy and paste it, and read the value of the new note.

**Acceptance Scenarios**:

1. **Given** a note with release velocity 20, **When** it is duplicated, **Then** the new note has 20.
2. **Given** notes with 20 and 110, **When** they are copied and pasted in any of the three paste modes (merge, replace, insert),
   **Then** the new notes have 20 and 110.
3. **Given** those notes, **When** they are copied, deleted and pasted, **Then** the pasted notes have 20 and 110.
4. **Given** notes copied in one song, **When** they are pasted into another song, **Then** they have the same values there.
5. **Given** a section with such notes, **When** the section is duplicated, **Then** the notes of the new section have the same values.

---

### User Story 2 - The exported file carries it (Priority: P1)

**Why this priority**: the value is only heard through an instrument that reads the file.

**Independent Test**: export the song after each edit of User Story 1 and read the note-offs.

**Acceptance Scenarios**:

1. **Given** a song after any edit of User Story 1, **When** it is exported as MIDI, **Then** the note-off of each copy carries
   the value of its original, and 64 for a copy of a note without one.
2. **Given** the same song, **When** it is saved and opened again, **Then** the copies still have their values.

---

### User Story 3 - Nothing else changes (Priority: P1)

**Why this priority**: songs without release velocities are nearly all songs, and their stored bytes must not move.

**Independent Test**: the same edits on notes without a value, the undo of each edit, and a locked track.

**Acceptance Scenarios**:

1. **Given** notes without a release velocity, **When** they are copied, pasted or duplicated, **Then** the new notes have none, and
   the stored song has the same form as before this feature.
2. **Given** any edit of User Story 1, **When** it is undone, **Then** the stored song is byte for byte the song before the edit.
3. **Given** a locked target track, **When** a paste or duplicate would add notes to it, **Then** it is refused with
   `pianoroll.track_locked` and the song is unchanged.
4. **Given** copied content without the value, **When** it is pasted, **Then** the new notes have none.

### Edge Cases

- A copy of a copy keeps the value.
- One group with notes that have a value and notes that have none: each new note ends like its own original.
- A drawn note, a step-entered note and `studio edit` with the operation that adds a note: no value, as today.
- A value of 64 is never kept on a note (MG-3556), so a copy cannot have one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Copying notes MUST take each note's release velocity along, and pasting MUST give it to the new note, in every paste
  mode, every track mapping and into another song.
- **FR-002**: Duplicating notes MUST give each new note the release velocity of its original.
- **FR-003**: Duplicating a section MUST keep the release velocities of its notes (true today; it MUST stay so).
- **FR-004**: Saving and MIDI export of a song with copied notes MUST carry their release velocities, by the rules of MG-3556.
- **FR-005**: A copy of a note without a release velocity MUST have none, and copied content without the value MUST give notes
  without one.
- **FR-006**: An edit that adds notes MUST be refused as a whole, with the existing code, when a release velocity is outside
  1 to 127 and is not "none".
- **FR-007**: Undo of each of these edits MUST bring back the stored song byte for byte. Locks and scopes MUST be checked as before.
- **FR-008**: The stored form and the MIDI bytes of every song without release velocities MUST stay the same; no golden song or
  stored hash changes.
- **FR-009**: The clarification of MG-3556 about a paste MUST be corrected by an amendment in its folder. Its gated text stays.

### Key Entities

- **Release velocity**: a note's optional value from 1 to 127; none means the usual end, written as 64.
- **Copied notes**: the notes held in memory between copy and paste. Never stored, never in the system clipboard.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After duplicate, after paste in each of the three modes, after cut and paste, after paste into another song and
  after a section duplicate, every new note has exactly the value of its original (20, 110 and none in the test).
- **SC-002**: The exported file of each of these songs ends the new notes with 20, 110 and 64.
- **SC-003**: Each undo gives back the same stored bytes.
- **SC-004**: The tests that hold the checks of SC-001 are red on the commit that adds them (ba602ff559) and green at the tip of the
  branch. Section duplicate was right before and is no reason for the red.

## Assumptions

- Offline and local: no provider, no network, no spend, no privacy change. The mark for private music travels with a paste as before.
- Tests use made-up songs only.
- Evidence: the logs of the tests named in tasks.md, from the gate that records the feature.
- Out of scope: showing or editing the value, a cut command, and tools that write new notes from a pattern.
