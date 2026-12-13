# Feature Specification: move a motif by scale steps

**Feature**: MG-1409 | **Created**: 2026-12-13 | **Status**: Draft
**Source**: CAP-0110 AC-4

## Background

A song plan can move a theme by a number of semitones. In C major, C E G moved by two semitones becomes D F# A, and F# is outside the key.
Musicians mostly want the same shape one scale step higher, D F A. The plan language cannot say that, and it says nothing about the F#.

## Clarifications

### Session 2026-12-13

The lead decided in advance that the documented default is taken where it can be changed later.

- Q: Which word says the new move? → A: the same kind of item as the move by semitones, named DIATONIC, with a whole number of scale steps.
- Q: What happens to a note outside the scale? → A: it moves with the scale note below it and keeps its distance to it.
- Q: Two semitone moves directly after one another: judged one by one? → A: as one move with their sum, so that up 2 and down 2 gives no warning.
- Q: Where and how often is a move named? → A: once, at the statement that contains it, also when other themes or phrases use the result; at most
  eight different notes, then how many more.
- Q: Is a warning or an error right for notes that leave the key? → A: a warning; many good pieces do this on purpose.

## User Scenarios & Testing

### User Story 1 - The motif moves inside the key (Priority: P1)

**Why this priority**: it is the usual way to repeat a motif higher or lower.

**Independent Test**: move C E G by one scale step in C major.

**Acceptance Scenarios**:

1. **Given** a plan in C major with the theme C5 E5 G5, **When** it is moved by one scale step, **Then** it sounds as D5 F5 A5.
2. **Given** the same theme, **When** it is moved by minus one, **Then** it sounds as B4 D5 F5.

### User Story 2 - The plan check names notes that leave the key (Priority: P2)

**Independent Test**: move C E G by two semitones in C major and read the warning.

**Acceptance Scenarios**:

1. **Given** a plan in C major, **When** C5 E5 G5 is moved by two semitones, **Then** a warning names F#5, and the song is still made.
2. **Given** a move by 12 semitones, **When** the plan is checked, **Then** there is no warning.

### Edge Cases

- A note that was outside the key before: it keeps its distance from the scale note below it, and the warning does not name it.
- A plan without a key: scale steps are counted in C major, the key such a song gets. There is no warning for semitone moves.
- A key whose scale has fewer or more than seven notes: one step goes to the next note of that scale.
- A plan that changes its key: a note that fits any of its keys is not named.
- Semitone moves directly after one another count as one move with their sum.
- Many notes leave the key: at most eight different ones are named, then how many more there are.
- A note that would leave the MIDI range: the plan is refused, as for semitone moves.

## Requirements

### Functional Requirements

- **FR-001**: A plan MUST be able to move a theme, or a theme used in a phrase, by a whole number of scale steps of the plan's key, up or
  down (-127 to 127; 0 changes nothing). Any other value is refused with the reason.
- **FR-002**: The lengths and rests MUST stay.
- **FR-003**: When a move by semitones takes notes of the key to notes outside all keys of the plan, one warning at the statement with the
  move MUST name these notes and the theme or phrase. The song is still made, with the same notes as before.
- **FR-004**: Plans that do not use the new move MUST give the same notes and hash as before.
- **FR-005**: The text form and the JSON form of a plan MUST both carry the new move and keep it when the plan is read and written again.

## Success Criteria

- **SC-001**: In the test plans 100 percent of the moved notes are the expected scale notes.
- **SC-002**: All fixed hashes of older plans stay.

## Assumptions

- Out of scope: moving notes of engine tracks, and repairing notes that leave the key.
- The plan's start key counts for scale steps, also when the key changes later, because a theme is worked out once for the whole song.
