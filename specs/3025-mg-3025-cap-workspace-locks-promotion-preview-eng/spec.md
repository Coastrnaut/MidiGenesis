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
- Q: Which target-side changes count? → A: Those that staging counts, by the same function; for a note the kind and fields of each side are added, any other item is listed by kind and identity (FR-003; research, QUX 1 and 3).
- Q: Where does the extra text appear? → A: In a new detail text beside the existing text(); text() stays byte-identical (FR-004).

### Session 2026-12-30 (research's sentences, QUX; the finding was read again against ede17c2281 and still holds)

- Q: May the preview have a conflict rule of its own? → A: No. By hand: both sides set note 7 to the same pitch (staging: none), the target only locks note 9 (staging: "locked"), both sides add a note with one number (staging: none, the incoming one gets a new number). An own rule would say the opposite of the promotion three times (FR-003).
- Q: What if staging fails? → A: Then the conflicts are unknown and the text says so with the code (FR-006).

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
it lists the conflicting edits, the same ones that would stop the promotion: what the main version and the candidate changed differently,
each with what each side changed. A note changed only on one side is not a conflict.

**Why this priority**: "conflicting edits" of the acceptance sentence.

**Independent Test**: A planted target that changed the pitch of note 7 and the velocity of note 9 since the base, and a candidate
that changes notes 7 and 12: one conflict (note 7, target: pitch; candidate: its fields). A planted preview that leaves out note 7
or lists note 9 is rejected.

**Acceptance Scenarios**:

1. **Given** a target branch whose head changed since the candidate's base, **When** the preview is read with that target, **Then** it lists exactly the conflicts that staging the candidate into that target reports, and for a note the changed fields of each side.
2. **Given** no target, or a target whose head is the base, **When** the preview is read, **Then** the conflict list is empty and says whether a target was compared.

### Edge Cases

- A note removed on one side and changed on the other is a conflict (delete_modify; the side's kind is shown).
- The same change on both sides is no conflict. Notes added on both sides with the same number are no conflict; the promotion gives the incoming one a new number.
- A stale preview (stored content not what was chosen) still lists timing from the stored versions, marked not current, as the existing delta; its conflicts could not be checked (ws.promote.hash).
- The existing preview text stays exactly as it is; timing and conflicts are given as extra lists and an extra text.
- The preview never promotes and stores nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): The preview MUST list every changed note (base to candidate) once, in ascending note id order, with its kind and changed fields (as now).
- **FR-002** (AC-1): Each listed note MUST carry its timing before and after: bar and beat (1-based) and the ticks within the beat, from that version's own meter (the base for before, the candidate for after), and its length in ticks; the side where the note is absent has no timing. When the start is not among the changed fields, the line says "same place; the bar count changed" if the two positions differ.
- **FR-003** (AC-1): When a target branch is given, the conflicts MUST be those that staging this candidate into that target reports (the same function, not a second rule): the same items with the same reasons (both_changed, delete_modify, add_add, locked, plan_not_merged, missing_track). For a note, the kind and changed fields of each side are added. Conflicts that are not notes are listed by kind and identity.
- **FR-004**: The existing preview fields, its states, its errors and its text MUST stay exactly as they are; the new lists and their text are additive.
- **FR-005**: The preview MUST stay read-only: it never promotes, never merges and stores nothing. The studio's Promote candidate window MUST show this text before the person chooses; Enter and Esc promote nothing. This is part of this feature.
- **FR-006**: If staging says there is nothing to take, the list is empty and the target counts as compared. If staging fails for another reason (no common version, content not what was chosen), the preview says that conflicts could not be checked and names the code; it never says "no conflicting edits".

### Key Entities

- **Note timing**: bar, beat, tick within the beat, length, for one side of one changed note.
- **Conflicting edit**: kind, identity and reason of staging; for a note also the target side's and the candidate side's kind and fields.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a planted candidate with 3 changed notes, all 3 are listed with correct timing on both sides (test `backlog.mg_3025.ac01_changed_notes_with_timing`).
- **SC-002**: For five planted pairs (same change on both sides, lock on the target only, delete against change, notes added with the same number, a chord changed on both sides) the list equals the staged promotion's conflicts, and equals what is written down by hand (test `backlog.mg_3025.ac01_conflicting_edits`).
- **SC-003**: The same checks run on a preview with a rule of its own (notes changed on both sides) and one meter for both sides fail in 5 places: the two timings of a meter change, the same change, the lock and the same number (test `backlog.mg_3025.ac01_planted_preview_rejected`); the existing MG-2481 preview test still passes unchanged.

## Assumptions

- Bars and beats follow each version's meter events; a beat is the meter's denominator note; tempo does not enter timing.
- Changed notes are counted from the candidate's base (its first parent), as the preview already does; staging uses the common version of the two branches.
- State on 2026-12-30: this branch builds the library part. The window part of FR-005 (src/gui) is outside the group's files; MG-3025 can't be recorded before it is built, here or under an MG id of its own.
