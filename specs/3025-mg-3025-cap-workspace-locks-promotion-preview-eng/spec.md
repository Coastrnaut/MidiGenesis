# Feature Specification: Promotion preview with timing and conflicting edits (MG-3025)

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3025: "New capability workspace-locks: promotion-preview. Preview lists changed notes, timing and conflicting edits; planted run where it does not hold (test must reject)." One acceptance sentence (AC-1, source row CX012-0070). Extends the MG-2481 promotion preview.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Which version's meter places each side of a note? → A: The "before" side uses the base version's time map, the "after" side the candidate's, so a candidate that changes the meter shows each side in its own bars (FR-002).
- Q: Is tempo part of "timing"? → A: No: timing is position and length in bars, beats and ticks; seconds are not shown, so a tempo change alone changes no note timing (FR-002).
- Q: Which target-side changes count? → A: Only note changes from the base to the target head (by note id); track, chord and control changes of the target are not conflicts (FR-003).
- Q: Where does the extra text appear? → A: In a new detail text beside the existing text(); text() stays byte-identical (FR-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where each changed note sits before promoting (Priority: P1)

Before promoting an assistant's candidate, the musician sees every note the candidate changes and where it sits: its bar and
beat before and after, and its length before and after. A note the candidate moved shows both places.

**Why this priority**: "changed notes, timing" of the acceptance sentence.

**Independent Test**: A planted candidate that moves one note from bar 3 beat 1 to bar 3 beat 3, lengthens another and adds a
third: the preview lists all three with the right positions and lengths. A planted preview with a wrong position is rejected.

**Acceptance Scenarios**:

1. **Given** a candidate that adds, removes, moves and alters notes, **When** the preview is read, **Then** every changed note is listed once, with its position (bar, beat, tick within the beat) and length before (absent when added) and after (absent when removed).
2. **Given** a song with a meter change, **When** a note after the change is listed, **Then** its bar and beat follow the song's own meter at that point.

---

### User Story 2 - See conflicting edits on the target before promoting (Priority: P1)

The musician kept editing the main version after asking for the candidate. When the preview is asked against the main version,
it lists the conflicting edits: notes that the main version changed since the candidate's base and that the candidate changes too,
each with what each side changed. A note changed only on one side is not a conflict.

**Why this priority**: "conflicting edits" of the acceptance sentence.

**Independent Test**: A planted target that changed the pitch of note 7 and the velocity of note 9 since the base, and a candidate
that changes notes 7 and 12: one conflict (note 7, target: pitch; candidate: its fields). A planted preview that leaves out note 7
or lists note 9 is rejected.

**Acceptance Scenarios**:

1. **Given** a target branch whose head changed notes since the candidate's base, **When** the preview is read with that target, **Then** it lists exactly the notes changed on both sides, by note id, with the changed fields of each side.
2. **Given** no target, or a target whose head is the base, **When** the preview is read, **Then** the conflict list is empty and says whether a target was compared.

### Edge Cases

- A note removed on one side and changed on the other is a conflict (the side's kind is shown).
- A note added on both sides cannot share an id, so it is never a conflict.
- A stale preview (stored content not what was chosen) still lists timing and conflicts from the stored versions, marked not current, as the existing delta.
- The existing preview text stays exactly as it is; timing and conflicts are given as extra lists and an extra text.
- The preview never promotes and stores nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): The preview MUST list every changed note (base to candidate) once, in ascending note id order, with its kind and changed fields (as now).
- **FR-002** (AC-1): Each listed note MUST carry its timing before and after: bar and beat (1-based) and the ticks within the beat, from that version's own meter (the base for before, the candidate for after), and its length in ticks; the side where the note is absent has no timing.
- **FR-003** (AC-1): When a target branch is given, the preview MUST list the conflicting edits: the notes changed both from the base to the target head and from the base to the candidate, in ascending note id order, each with the kind and changed fields of each side.
- **FR-004**: The existing preview fields, its states, its errors and its text MUST stay exactly as they are; the new lists and their text are additive.
- **FR-005**: The preview MUST stay read-only: it never promotes, never merges and stores nothing. The studio promotion dialog showing the new lists is a split for the studio window slot.

### Key Entities

- **Note timing**: bar, beat, tick within the beat, length, for one side of one changed note.
- **Conflicting edit**: note id, the target side's kind and fields, the candidate side's kind and fields.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a planted candidate with 3 changed notes, all 3 are listed with correct timing on both sides (test `backlog.mg_3025.ac01_changed_notes_with_timing`).
- **SC-002**: For a planted target with 2 changed notes, of which 1 is also changed by the candidate, exactly 1 conflict is listed with both sides' fields (test `backlog.mg_3025.ac01_conflicting_edits`).
- **SC-003**: Planted false previews (a changed note left out, a wrong position, a missing conflict, a one-sided note listed as a conflict) are rejected by the oracle in 4 of 4, and the existing MG-2481 preview test still passes unchanged (test `backlog.mg_3025.ac01_planted_preview_rejected`).

## Assumptions

- Bars and beats follow each version's meter events; a beat is the meter's denominator note; tempo does not enter timing.
- The target head is compared with the candidate's base (its first parent), the same base the preview already uses.
