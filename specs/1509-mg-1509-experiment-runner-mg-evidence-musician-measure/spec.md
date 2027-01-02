# Feature Specification: The same passage of two candidates, with a switch between them (MG-1509)

**Feature Branch**: `feat/done-main-2-0102` (ledger id MG-1509; written after the fact: the behaviour was already on main)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-1509, AC-1: "The matched passage of two candidates can be played with a switch between them." Fail: "The comparison plays whole candidates only."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare one passage (Priority: P1)

A musician has two candidates and wants to hear the same few bars of both, not the whole songs. They choose the bars, play,
and switch sides while it plays.

**Why this priority**: it is the whole request.

**Independent Test**: load two versions, choose bars, play, switch, and read which bars repeat.

**Acceptance Scenarios**:

1. **Given** two loaded versions, **When** the musician chooses bars 9 to 10, **Then** only these bars, with the chosen bars
   around them, repeat.
2. **Given** the passage is playing on one side, **When** the musician switches, **Then** the other side plays the same bars.
3. **Given** two stored candidates of one task, **When** the musician chooses one as side A and the other as side B, **Then**
   both are loaded in the same player.

### Edge Cases

- Bars beyond the end of the song: refused; the earlier choice stays.
- Nothing is loaded, or the song has changed since: refused with a reason.
- Playing through an external MIDI device: no passage is offered there, and the player says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The musician MUST be able to choose a range of bars, and playback MUST stay within it and its chosen lead-in and
  lead-out.
- **FR-002**: A switch during playback MUST keep playing and MUST keep the same bars.
- **FR-003**: Each side MUST accept a stored candidate, so that two candidates can be compared.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a switch the passage starts and ends at the same bars as before, and playback continues.
- **SC-002**: Choosing a passage changes neither song.

## Assumptions

- The ledger's title speaks of the experiment runner; the acceptance describes the A/B player in the studio. The acceptance
  is followed.
- "Matched passage" means the same bar numbers on both sides. Finding similar music at different bars is not claimed.
- MG-501 built the passage and MG-1073 the choice of a candidate for side A. This feature adds no code and no test.
- The ledger's test name `backlog.cap_0169.ac01_matched_passage_switch` does not exist; the tests in the plan stand in for it.
