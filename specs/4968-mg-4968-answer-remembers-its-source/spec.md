# Feature Specification: A motif answer remembers the bars it was made from (MG-4968)

**Feature Branch**: `feat/mg-4967-4968-moved-section`

**Created**: 2026-12-26

**Status**: Draft

**Input**: User description: "A motif answer is still accepted after its source bars were rewritten"

## Background

"Answer motif" repeats some bars of a part later in the song, higher or lower. The answer is stored as a proposal and waits. When the song changes
meanwhile, the program compares the bars that the answer writes, not the bars it was made from.

Example: the Lead plays C4 F4 B4 in bar 1. The person makes an answer five semitones up in bar 9 and doesn't accept it yet. Then the person rewrites
bar 1 to D4 D4 D4. Today the answer F4 A#4 E5 is accepted on the newer song. It answers a motif that no longer exists, and nobody says so.

## Clarifications

### Session 2026-12-26 (autonomous defaults, recorded as reversible decisions)

- Q: What counts as a change of the source? → A: a note of the answered part that starts in the source bars and has another start, length, pitch, velocity
  or articulation, or was added or removed. Other parts and other bars do not count (FR-002).
- Q: Is the answer refused only with the merge option? → A: No, on both ways of accepting a stored answer on a newer song. MG-4156 lets a proposal through
  without the merge option and says that the check was skipped; for an answer that would leave the fault open (FR-003).
- Q: Can the person still take the answer? → A: Yes, by promoting its draft: every promotion route names the changed bars and lets the person decide (MG-1240,
  MG-4737) (FR-005).
- Q: What about answers stored before this feature? → A: They have their source bars in the text of their version, so they are read the same way (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A stored answer to rewritten bars is refused (Priority: P1)

A person made an answer on the command line, rewrote the source bars and now accepts the answer.

**Why this priority**: the song gets an answer to something that is no longer in it, without a word.

**Independent Test**: the example of the background with the studio commands.

**Acceptance Scenarios**:

1. **Given** the example, **When** the answer is accepted on the newer song, with or without the merge option, **Then** it is refused as made on changed
   material, the refusal names the Lead, source bar 1 and the changed bar, and the song is unchanged.
2. **Given** the same, **When** the proposals are listed, **Then** the answer is shown as stale with the same reason.
3. **Given** an answer whose source bars did not change while another part or bar did, **When** it is accepted with the merge option, **Then** it is accepted.
4. **Given** the refused answer, **When** the answer is made again from the new bars, **Then** it can be accepted.

### User Story 2 - The window does not prepare such an answer again (Priority: P1)

A person made the answer in the "Develop an idea" panel. After a change of the song the panel offers to prepare the same part on the current song.

**Why this priority**: the window is where most people do this.

**Independent Test**: the example with the panel.

**Acceptance Scenarios**:

1. **Given** the example, **When** the person accepts, **Then** the panel says that the answer was made from bar 1 of the Lead and that it has changed, and it
   doesn't offer to prepare the same answer; "Make a new proposal" stays.
2. **Given** a change elsewhere, **When** the person accepts, **Then** the offer appears as before.

### User Story 3 - A promotion says it (Priority: P2)

A person promotes the draft that holds the answer.

**Why this priority**: the promotion is the person's own decision, but it must not be silent.

**Independent Test**: `studio branch promote` on the draft.

**Acceptance Scenarios**:

1. **Given** the example, **When** the draft is promoted, **Then** the result is stored and the report names the changed source bars.

### Edge Cases

- The answered part was deleted: the answer is refused as today, because the part is gone.
- The source was changed and changed back: nothing differs, the answer is accepted.
- An answer of several bars: the refusal names all source bars and which of them changed.
- Only the harmony of the source bars changed: no refusal for that alone; harmony under the answer is checked as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A stored motif answer MUST name the bars it was made from in a form that the program can read back.
- **FR-002**: An answer counts as made on changed material when a note of the answered part that starts in the source bars differs between the version it was made on
  and the current song.
- **FR-003**: Accepting such an answer on a newer song MUST be refused with `ws.proposal.context_stale`, naming the part, the source bars and the changed bars, and
  storing no change of the song. The list of proposals MUST show the same state.
- **FR-004**: The "Develop an idea" panel MUST NOT prepare such an answer again and MUST give the reason.
- **FR-005**: Promotions MUST stay allowed and MUST name the changed source bars.
- **FR-006**: Answers stored earlier MUST be read by the same rule. No stored record is rewritten.
- **FR-007**: Proposals that are not motif answers MUST behave as before.

### Key Entities

- **Source bars**: the bars of one part that an answer repeats.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the example, 0 of 3 ways to accept (command line with and without the merge option, window) put the old answer into the song.
- **SC-002**: With a change outside the source bars, all ways accept as before.
- **SC-003**: With only the answer's own bars compared, the test of every story fails.

## Assumptions

- The stored answer keeps the wording of its version ("answer of bars 1-1 at bar 9 (real +5)"); that text is now a format.
- MG-1238, MG-1633 and MG-2169 stay as they are; this adds the bars that they did not know of.
- New visible wording is listed for the owner.
