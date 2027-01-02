# Feature Specification: a true parallel is found when a third part crosses it

**Feature**: MG-5031
**Created**: 2026-12-26
**Status**: Draft
**Input**: Two parts move in true fifths, C4 to D4 and G4 to A4. A third part goes from E4 to C5 and crosses the upper one. The theory
check's metric findings don't report the fifths.

## The fault

The metric reading sorts the sounding notes by height and compares the lowest with the lowest, and so on. When a third part crosses,
the notes of one part get another place in the order, and the reading compares notes of different parts. Research found it (R306,
case Y01); it was there before MG-4190 too. MG-4190 mends the opposite fault: a parallel reported where none is.

## Clarifications

### Session 2026-12-26

- Q: Does the parallel rate change? → A: No. Its version-1 formula, its values and its number of compared pairs stay. The new finding
  says `by_part`, so a reader can see that the rate doesn't count it.
- Q: When can two parts be followed? → A: Both sound one note at both onsets, and no other part sounds that note.
- Q: What if the two parts cross each other? → A: Nothing changes; MG-4190's rule covers them.
- Q: What if the number of sounding notes changes from one onset to the next? → A: Nothing changes; the rate skips such places, and so does
  this rule. A part that enters is not a part that crosses.
- Q: Do the new findings count when parts are merged? → A: No (lead's decision of 2026-12-26, reversible). A refused AI proposal or a
  held-back part can be an answer that somebody paid for. Whether they should count is MG-5107, which waits for the owner.
- Q: Which recorded expectations change? → A: None. Of the 24 reference songs only main-12 gets new findings, and no expectation of
  its findings is recorded.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The fifths are reported (Priority: P1)

A person checks a song with three parts, one of which crosses another.

**Why this priority**: a fault that the check is there to find goes unsaid.

**Independent Test**: small songs of three parts with two onsets.

**Acceptance Scenarios**:

1. **Given** C4 to D4, G4 to A4 and E4 to C5 in three parts, **When** the song is checked, **Then** exactly one parallel fifth is
   reported, at the second onset, and it names the first two parts. (Planted: pairs by height only.)
2. **Given** C3 to D3, C4 to D4 and G3 to E4, **When** the song is checked, **Then** exactly one parallel octave is reported.
3. **Given** the fifths and a third part that stays between them (E4 to F4), **When** the song is checked, **Then** the fifth is
   reported once, as before. (Planted: found twice.)

### User Story 2 - The rates stay (Priority: P1)

**Independent Test**: the 24 reference songs against their recorded values.

**Acceptance Scenarios**:

1. **Given** any reference song, **When** it is checked, **Then** every voice rate has its recorded value, and the findings without
   `by_part` plus the counted places, divided by the observations, give it. (Planted: the mark left out.)

### User Story 3 - Nothing is refused that was accepted before (Priority: P1)

A person has added a part to a song. An AI proposal made before that comes back and brings such a fifth.

**Why this priority**: a refused proposal can be a paid answer.

**Independent Test**: a song, an older proposal and the person's new part, with and without a crossing.

**Acceptance Scenarios**:

1. **Given** a proposal that brings a fifth which only the new rule finds, **When** it is placed on the person's newer song, **Then**
   it is accepted as today, and a merge that brings it asks for no approval. (Planted: the marked findings count in merges.)
2. **Given** the same proposal without a crossing part, **When** it is placed, **Then** it is refused, as today.

### Edge Cases

- A third part doubles one of the two notes: the parts can't be told apart, so nothing new is reported. (Planted: doubled notes accepted.)
- One of the two parts plays chords: not followed.
- Contrary motion to the same interval is no parallel.
- With a third part between two crossing parts, a false parallel can still be reported; that is MG-4994.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When two parts that can be followed both move in the same direction, don't cross each other, and are a fifth or an octave
  apart (or that plus octaves; a unison can't be followed) at both onsets, the check MUST report it, also when a third part crosses.
- **FR-002**: Each such place MUST be reported once.
- **FR-003**: A finding that the parallel rate doesn't count MUST say `by_part`; no other finding may.
- **FR-004**: No voice rate, no number of observations and no counted place may change.
- **FR-006**: A finding marked `by_part` MUST be reported by the theory check only. It MUST change no merge, no AI proposal, no AI run
  and no edit that is applied again.
- **FR-005**: The command reference MUST state the finding and its mark.

## Success Criteria *(mandatory)*

- **SC-001**: The case that research found gives one finding instead of none.
- **SC-002**: All recorded rates of the 24 reference songs stay equal in every digit.
- **SC-003**: The recorded check results of main-01, main-03 and main-06 stay byte for byte as far as this feature goes.

## Assumptions

- The merge check reads the same findings, so it has to leave the marked ones out. MG-5107 asks the owner whether they should count.
