# Feature Specification: Other sections keep their planned engine (MG-2033)

**Feature Branch**: `feat/small-4-0102` (ledger id MG-2033; the behaviour was already on main, this feature adds the missing test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-2033, AC-1: "keep planned engine outside regenerated section: other sections keep the planned engine." Fail: "Regeneration reassigns engines song-wide."

## Clarifications

### Session 2027-01-02

- Q: What counts when the revision role proposes no change for the test song? → A: then FR-003 is not shown; the test song must be one for which it proposes at least one change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new take of a few bars changes nothing else (Priority: P1)

A song's plan names one engine for the verse and another for the chorus. Someone has a few verse bars written again. The song
must still say that the chorus belongs to its own engine.

**Why this priority**: it is the whole request.

**Independent Test**: write bars 2 and 3 of an eight-bar song again and read the engine of each bar.

**Acceptance Scenarios**:

1. **Given** a plan with other engines in the second section, **When** bars of the first are written again, **Then** every bar of every track keeps the engine that the plan names for it.
2. **Given** the changes that the revision role proposes for that song, **When** each is applied, **Then** the same holds.
3. **Given** a song in which one engine was set for the whole track, **When** it is checked, **Then** it is refused.

### Edge Cases

- The bars written again keep the planned engine too, because that engine wrote them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Writing bars again MUST NOT change the engine recorded for any other bar of the track.
- **FR-002**: It MUST NOT change the engine recorded for another track.
- **FR-003**: Both MUST hold for the changes that the revision role proposes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 of 8 bars of both tracks keep their engine after bars 2 and 3 of either track are written again.
- **SC-002**: The planted song with one engine for the whole track is refused.
- **SC-003**: The revision role proposes at least one change for the test song, and each of them keeps every engine.

## Assumptions

- "Section" in the request means the bars that are written again; they may be a part of a section.
- The engine of a bar is what the song's own record says, together with the plan.
