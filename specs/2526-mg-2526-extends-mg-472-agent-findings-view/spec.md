# Feature Specification: Findings navigation linked to an immutable revision (MG-2526)

**Feature Branch**: `feat/r7-g131-roles` (spec directory `2526-mg-2526-extends-mg-472-agent-findings-view`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Rule-8 addition to the passed MG-472 (agent findings view). Ledger AC-1 (residual after MG-472): "Existing
findings assertion has metric/bar/value; linking immutable revision on navigation is distinct." Today every finding's
navigation target is resolved on the moving head of the session's branch, so after the person edits, choosing a
finding may land on other notes than the ones the view showed.

## Clarifications

### Session 2026-12-21

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals.

- Q: Does the view's text show the revision? → A: No; the existing text stays byte-identical (FR-006). The revision is
  part of the view's data for callers that navigate.
- Q: What does "stale" compare? → A: The view's revision token with the current head token of the same branch; reading
  the head stores nothing. A missing branch is reported with the workspace's existing error.
- Q: Which finding fields drive re-resolution? → A: The finding's own track, first bar, bar count and cited notes as
  recorded, the same inputs the view used.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Navigation reproduces the version the view showed (Priority: P1)

The findings view names the exact saved version (revision id and token) its navigation targets were worked out on, and
every target carries it. Resolving a finding again against that version gives the same track, bars, ticks, sections
and cited notes even after the person has edited the song. The view also says when the branch has moved on since it was
built, so the person can refresh it.

**Why this priority**: it is the whole ask.

**Independent Test**: `backlog.mg_2526.ac01_revision_link`.

**Acceptance Scenarios**:

1. **Given** a view built at head H1 with a finding citing note N, **When** the person deletes N and moves other
   material, **Then** resolving the finding at H1 gives exactly the original target (N present), while a view rebuilt
   on the new head shows N missing.
2. **Given** the same view, **When** the head has moved, **Then** the view reports it as stale; **When** it is rebuilt,
   **Then** it is not stale and names the new head.
3. **Given** an unknown revision, **When** a finding is resolved against it, **Then** the workspace's existing error is
   returned and nothing is stored.

### User Story 2 - The check catches head-based navigation (Priority: P2)

**Independent Test**: `backlog.mg_2526.ac01_planted`: a resolver that uses the head instead of the recorded version
fails the same assertions.

### Edge Cases

- A view built on a branch with no edits since: never stale.
- A finding whose bars lie outside the song at that version: resolved exactly as the view resolved it (not in song).
- The revision of another branch: resolved against that version, since revisions are immutable and shared.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The findings view MUST name the revision id and token its targets were resolved on.
- **FR-002**: Every navigation target MUST carry that revision id.
- **FR-003**: Resolving a finding against a given revision MUST use that revision's score, never the head, and MUST
  give a target equal to the view's for the revision the view was built on.
- **FR-004**: Resolving against an unknown revision MUST return the workspace's existing error and store nothing.
- **FR-005**: The view MUST report whether the branch head token differs from the token it was built on; reading the
  head stores nothing.
- **FR-006**: Existing finding text, view text, ordering and records MUST stay byte-identical.
- **FR-007**: No MCP tool, command or screen element is added; nothing is recomputed, stored or sent.

### Key Entities

- **Findings view**: plus the revision id and token it was built on.
- **Navigation target**: plus the revision id it was resolved on.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of findings resolved at the view's revision equal the view's targets after the branch moved.
- **SC-002**: The stale report is right in 2 of 2 states (moved, rebuilt).
- **SC-003**: 0 bytes change in existing finding and view text.
- **SC-004**: The planted head-based resolver is caught (1 of 1).

## Assumptions

- Saved versions are immutable (MG-301 workspace); reading one stores nothing.
