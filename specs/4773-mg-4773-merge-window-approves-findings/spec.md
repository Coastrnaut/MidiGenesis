# Feature Specification: The merge window shows and approves each finding (MG-4773)

**Feature Branch**: `feat/mg-4772-4773-made-from`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "The studio's merge window shows each musical finding of the merged song in a sentence and lets the person
approve each one, as the command line can."

## Background

A merge can be clean and still sound wrong: two parts move in parallel fifths, or land on top of each other. MG-745 holds such a merge until
the person approves the findings. The command line can approve (`--accept-semantic`). The studio's merge window cannot: it answers "Not
merged" with a list of internal keys, and the merge can never be finished there. No other feature covers this: MG-1621 is about the list and
the record, MG-2618 about naming clashes, MG-2663 about the sentences.

## Clarifications

### Session 2026-12-25 (autonomous defaults, recorded as reversible decisions)

- Q: One box for all findings or one per finding? → A: One per finding, as the task asks (FR-002).
- Q: What happens to the ticks when an answer to a conflict changes? → A: A finding that stays keeps its tick; a new one is open (FR-004).
- Q: When does a finding stay? → A: When the finding and its sentence are both the same. A chord fit that falls by 50% instead of 25% is another
  finding: the person accepted the smaller fall (FR-004, FR-003).
- Q: What happens to a prepared merge when "Merge from" or the scope changes afterwards? → A: It is dropped, and the person prepares again.
  Otherwise the merge of one branch would be stored under the name of another (FR-008).
- Q: And when the window prepares again by itself because another writer changed the branch (MG-5350, newer than this spec)? → A: As with a
  changed answer: what is the same stays approved, and what is new is shown and asked first (FR-004; decided on 2026-12-31).
- Q: Is Merge greyed out while approvals are open? → A: No. It answers how many are open, because a grey button gives no reason (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Approve and merge (Priority: P1)

A person merges a harmony part. After Prepare, the window lists the parallel fifths with parts, bar and beat. The person ticks each finding
they accept and presses Merge.

**Why this priority**: today the work is stuck; the person must leave the studio to finish it.

**Independent Test**: prepare a merge with three findings, tick them all, merge.

**Acceptance Scenarios**:

1. **Given** a merge with three findings, **When** it is prepared, **Then** the window shows three sentences, each with its own unticked
   box, and nothing is stored.
2. **Given** all three are ticked, **When** Merge is pressed, **Then** the merge is stored as one version, and that version records the
   approval of the three findings as the command line does.
3. **Given** one is not ticked, **When** Merge is pressed, **Then** nothing is stored, the window says how many are open and stays open with
   the ticks kept.

### User Story 2 - The approval fits what will be stored (Priority: P1)

The answers to the conflicts decide what the merged song is, so they can add or remove findings.

**Why this priority**: an approval of something else than what is stored would be worthless.

**Independent Test**: a conflict where one answer makes fifths and the other does not.

**Acceptance Scenarios**:

1. **Given** a conflict whose incoming value makes a finding, **When** the person changes the answer to it, **Then** the finding appears
   unticked; **When** they change it back, **Then** it goes away.
2. **Given** a ticked finding "Chord fit of Lead falls by 25%", **When** another answer makes it 50%, **Then** the new sentence is unticked and
   Merge stores nothing until it is ticked.
3. **Given** findings that were approved, **When** the person presses Prepare again, **Then** every box is unticked again.

### User Story 3 - A merge without findings is as before (Priority: P2)

**Why this priority**: most merges have none.

**Independent Test**: the existing merges of the window.

**Acceptance Scenarios**:

1. **Given** a merge without findings, **When** it is prepared and merged, **Then** no list is shown, and the stored version records no
   approval.

### Edge Cases

- Another writer stored a version of the branch after the ticks: the window prepares again by itself (MG-5350) and asks about the change. A
  finding with the same key and sentence keeps its approval. When a finding is new or its sentence changed, nothing is stored or asked before
  the person has seen and ticked it.
- The answers cannot be combined yet (a locked item): no list is shown; Merge names the reason as before.
- "Merge from", the scope or a bar number changes after Prepare: nothing stays prepared, and Merge is not available until the next Prepare.
- Many findings: the list scrolls; every finding has its own box.
- Keyboard and screen reader: the list has a name, is in the tab order, and a box is ticked with the space bar.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After Prepare the window MUST show every finding of the song that the current answers would store, one sentence each, in the
  words of the command line.
- **FR-002**: Each finding MUST have its own approval, open at first.
- **FR-003**: Merge MUST store only when every finding of the song that is stored is approved with the sentence that
  it has there; otherwise it MUST store nothing and say how many approvals are open.
- **FR-004**: When an answer changes, or the window prepares again because the branch has a newer version, the list MUST follow. A finding whose identity (kind, place, parts) and sentence are both unchanged
  keeps its approval; every other one is open.
- **FR-005**: The stored version MUST record the approval in the form of MG-745.
- **FR-006**: Without findings the window MUST show no list and store as before.
- **FR-007**: The list MUST be usable with the keyboard and named for a screen reader.
- **FR-008**: When the source, the scope or a bar number changes after Prepare, the prepared merge and its approvals MUST be dropped.

### Key Entities

- **Finding**: a musical problem that the merged song has and the current song has not.
- **Approval**: the person's tick on one finding of one prepared merge; it is not kept anywhere but in the stored version's record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A merge with findings can be finished in the window without another tool.
- **SC-002**: With one approval missing, 0 versions are stored.
- **SC-003**: The record of an approved merge is the same as the command line's for the same merge.
- **SC-004**: The existing checks of the window pass unchanged.

## Assumptions

- Approving all findings with one click is not offered: each is read once. There are usually few.
- Which findings exist and their sentences belong to MG-745 and MG-2663 and do not change.
- New visible wording is listed for the owner.
