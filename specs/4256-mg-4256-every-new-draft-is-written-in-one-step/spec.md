# Feature Specification: A new draft and its first version are always written together (MG-4256, first part)

**Feature Branch**: fix/closeout-4256-4310
**Created**: 2026-12-26
**Status**: Draft
**Input**: MG-4109 stores a proposal's new draft and its first version in one step. Other places still use two steps, so a failure between them leaves an empty draft. The acceptance follows the outside reader's sentences (group UUU), which replace the ledger's.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A register fix that fails leaves nothing behind (Priority: P1)

A person asks for a fix of two tracks that share one register. The fix is staged on a draft of its own. When it is refused or the disk fails, the list of drafts looks as it did before.

**Why this priority**: an empty draft looks like a suggestion, and the person opens it and finds the unchanged song.

**Independent Test**: count drafts and recorded events before and after a refused and a failed fix.

**Acceptance Scenarios**:

1. **Given** a song with an overlap, **When** the store fails while the fix is written, **Then** the fix reports the failure and the numbers of drafts and events are unchanged.
2. **Given** a plan whose name check refuses it, **When** it is staged on a new draft, **Then** the numbers of drafts and events are unchanged.
3. **Given** a plan that declares locks the song doesn't have, **When** it is staged on a new draft, **Then** the draft and both versions (music, then locks) are stored, or nothing is.
4. **Given** a fix that succeeds, **When** it is stored, **Then** its draft name, authors, base version and music are those of today.

---

### User Story 2 - An import with a recovery journal is whole (Priority: P2)

A person imports an old song that has a recovery journal. The recovered state stands on a draft of its own.

**Why this priority**: an empty "recovered" draft suggests that the recovered work was lost.

**Independent Test**: import a song and its journal with a store that fails on the recovered draft.

**Acceptance Scenarios**:

1. **Given** a song and its journal, **When** the import succeeds, **Then** the recovered draft starts at the song's first version and holds the journal's last state.
2. **Given** the same files, **When** storing the recovered draft fails, **Then** the import reports the failure and there is no recovered draft.

---

### User Story 3 - A paid run has its place before it sends (Priority: P1)

A person starts a paid run from a sentence or with the song command. The draft of the run exists before the first request leaves.

**Why this priority**: a paid answer without a stored place is lost money. The ledger's first wording would have moved the draft into the write of the answer.

**Independent Test**: a stand-in provider looks into the store at the moment it is called.

**Acceptance Scenarios**:

1. **Given** a run from a sentence, **When** the stand-in provider is called, **Then** the run's draft and the record of the send are already stored.
2. **Given** a store that can't create the draft, **When** a run starts, **Then** it is refused and nothing is sent.
3. **Given** the song command, **When** its steps are read in the source, **Then** the draft is created before the planner is asked.

---

### User Story 4 - A new two-step place is noticed (Priority: P2)

A developer adds a feature that creates a draft first and fills it later. The check names the file before the feature reaches anybody.

**Why this priority**: it protects nothing by itself, but keeps the first three stories true.

**Independent Test**: a check of the sources compares every place that creates a branch with a list of reasons.

**Acceptance Scenarios**:

1. **Given** the sources, **When** the check runs, **Then** each place is in the list with its reason and its count.
2. **Given** a new place that isn't in the list, **When** the check runs, **Then** it fails and names the file.

### Edge Cases

- The song moves on while a fix is worked out: the fix is refused as stale and no draft is left.
- The fix changes nothing: it is refused and no draft is left.
- The song itself is stored before the recovered draft of an import. When the second write fails, the import fails as a whole; what its caller then does with the half-made song is unchanged by this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A register fix MUST store its draft, the draft's event and all its versions in one step, or nothing.
- **FR-002**: A plan staged on a new draft that declares locks MUST store the music and the locks as two versions in that same step.
- **FR-003**: An import with a recovery journal MUST store the recovered draft and its version in one step.
- **FR-004**: The draft of a paid run MUST be stored before its first request, and MUST NOT be moved into the write of the answer. This holds for Write from a sentence and for the song command.
- **FR-005**: A check MUST find every place in the program's sources that creates a branch by itself and compare file and count with a list that gives a reason for each.
- **FR-006**: The check MUST also fail when the song command asks its planner before it has created the draft.
- **FR-007**: A successful fix or import MUST keep today's draft names, authors, reasons, base versions and refusal codes.

### Key Entities

- **Draft**: a branch of the song that holds a suggestion or recovered work until the person takes it.
- **List of places**: file, count and reason of every place that creates a branch without its first version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 3 of 3 failures (a refused name, a failed store for one version, a failed store for two versions) the numbers of drafts and events are unchanged. Planted fault: the draft is created first.
- **SC-002**: A failed recovered draft leaves 0 drafts besides the song. Planted fault: the two steps of today.
- **SC-003**: At the stand-in provider's call the run's draft is stored in 1 of 1 runs. Planted fault: the draft is created after the send.
- **SC-004**: The check names a new place and a song command that asks its planner first (2 of 2), and passes on the sources as they are. Planted faults: one more
  place; the planner asked before the draft.

## Assumptions

- The reimport of an edited file, automatic revision and the template alternative also use two steps. They belong to MG-4684, by the outside reader's sentences; the list names them as known two-step places of that feature.
- A branch the person asks for, a branch at a stored version, an album run, a script and a song in memory have no first version of their own, so a separate step is right.
- No visible sentence changes, and no stored form changes.

## Clarifications

### Session 2026-12-26

No person was asked; the answers are the outside reader's or the careful default.

- Q: Does a paid run's draft join the write of its answer? → A: No. The place comes first (FR-004).
- Q: Who does the reimport, automatic revision and template alternative? → A: MG-4684.
