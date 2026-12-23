# Feature Specification: "Lower" and "higher" stay in the range of the instrument (MG-4148)

**Feature Branch**: `fix/mg-4131-tuned-range` (after MG-4131, which brings the range of an instrument in its song)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Re-check of MG-2582 (gap G1): "Lower" or "higher" on many instruments gives an alternative that the program itself refuses.

## Why

A person selects a violin melody, opens Regenerate and chooses "Register: lower". The program writes the new notes into the range
that belongs to strings in general, down to the double bass, and then checks them against the violin. It refuses its own proposal.
The person reads a code and "Nothing would change; there is nothing to create", which is not the reason.

## Clarifications

### Session 2026-12-22

Decided with documented defaults (standing rule: no question to a person for a reversible choice).

- Q: Does the range count only for "lower" and "higher", or for every steering choice? → A: for every steering choice, from the first
  note the engine writes; a contour line or a doubled note could leave the range too.
- Q: What happens to actions that were made before this feature with the same seed? → A: nothing. Their candidates keep their notes;
  only a new action with the same seed can give other notes.
- Q: What does the status line say when some alternatives are refused and the others change nothing? → A: "No alternative changes the
  song; N of M were refused: REASON".
- Q: What if the notes that are there lie outside the instrument? → A: they stay, and the new notes go to the nearest place in the range.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A lower or higher version that the instrument can play (Priority: P1)

A person asks for a lower or higher version of a violin, trumpet or clarinet part and gets one that the instrument can play, or an
honest sentence that the goal was not reached.

**Why this priority**: today the choice cannot be used at all for these instruments.

**Independent Test**: a violin melody between D4 and D5; Regenerate, "lower", offline engine: the preview shows a change.

**Acceptance Scenarios**:

1. **Given** a violin, a trumpet or a clarinet melody, **When** the person asks for "lower" or "higher" with any of five seeds,
   **Then** no alternative is refused for its range, and every new note can be played by the instrument.
2. **Given** a part that is already at the lowest end of its instrument, **When** the person asks for "lower", **Then** the
   alternative keeps to the instrument and the preview says that the register was not reached.
3. **Given** a song in Drop C, **When** the person asks for a lower guitar part, **Then** the new notes may go down to C2 and are
   not refused.
4. **Given** a lead part, **When** the person uses any steering choice, **Then** the notes are the same as before this feature.

---

### User Story 2 - A refused alternative says why (Priority: P2)

A person who gets a refused alternative reads the reason in words, and the line below the preview does not say something else.

**Why this priority**: refusals become rare with story 1, but locks and other rules still cause them.

**Independent Test**: a preview whose alternative is refused; the status line and the preview name the reason.

**Acceptance Scenarios**:

1. **Given** a preview in which every alternative is refused, **When** the person reads the status line, **Then** it says that the
   alternatives were refused and why, not "Nothing would change".
2. **Given** a preview whose alternatives are the same as the song, **When** the person reads the status line, **Then** it says
   "Nothing would change; there is nothing to create" as before.

### Edge Cases

- The usual range of the role and the range of the instrument share less than an octave: the range of the instrument counts.
- An instrument without an entry of its own in the catalogue: the range of the role counts, as before; such notes are never refused for
  their range.
- Drums and percussion: no register, as before.
- Existing notes outside the range of the instrument (for example in an opened song): they stay; only new notes keep to the range.
- Steering with density or contour only: the new notes keep to the same range, from the first note the engine writes.
- An action made before this feature: its candidates keep their notes; nothing is computed again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With any steering choice, new notes of Regenerate and Vary MUST lie in the range that the check of proposals uses for
  this instrument in this song (the range of MG-4131), narrowed by the usual range of the role when both share an octave or more.
- **FR-002**: The range used for writing and the range used for checking MUST come from the same rule.
- **FR-003**: For a part whose instrument range equals its role range (a lead part), the notes MUST be the same as before.
- **FR-004**: Without a steering choice, the notes of Regenerate and Vary MUST be the same as before.
- **FR-005**: The range of an instrument that song building and the other checks use MUST stay as it is.
- **FR-006**: When every alternative of a preview is refused, the status line MUST say "Refused: REASON" with the first reason in
  words.
- **FR-007**: When some alternatives are refused and none of the others changes anything, the status line MUST say "No alternative
  changes the song; N of M were refused: REASON".
- **FR-008**: The preview MUST keep saying whether each requested direction was reached.
- **FR-009**: The preview MUST give the reason in words for every refused alternative, also when others change something.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 30 cases (3 instruments, 2 directions, 5 seeds) 0 alternatives are refused for their range.
- **SC-002**: In those 30 cases 100% of the new notes lie in the range of the instrument.
- **SC-003**: For a lead part, all 10 steering choices with 5 seeds give the same notes as before (50 of 50).
- **SC-004**: The committed song plans build to the same music as before.
- **SC-005**: A person who gets only refused alternatives reads the reason in the window without opening anything else.
- **SC-006**: Without a steering choice, violin, trumpet and clarinet parts with 5 seeds give the same notes as before (15 of 15).

## Assumptions

- MG-4131 is on the same branch and gives the range of an instrument in its song and the reasons in words.
- The person reaches this in the studio (Regenerate, Vary); the same choices go through the variant job, so nothing else changes.
- Regenerate without a steering choice stays near the notes that are there. It can still, rarely, write a note that the instrument
  cannot play; the check refuses that with its reason. Changing it would change notes that people get today, so it is left as it is.

## Out of Scope

- Whether the answer of a connected model is lower or denser (an id is proposed in the report).
- The test gaps G2 of the re-check (full, interrupted and closed sessions).
