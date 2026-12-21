# Feature Specification: The coordinator holds its windows, refusals and limits

**Feature Branch**: `feat/g-task-runs`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2975, additions to MG-218: "AC-1: generation specialists in proposal stage with one (track, section) window
each (MG-614) | AC-2: Invalid on stale snapshot, on failed dry run and on no-effect proposals is not asserted | AC-3:
enforcement of the calls per role and the output tokens per session is not asserted; cancellation tested single-threaded,
not a concurrent cancel"

## Background

The coordinator runs a session of roles on one version of the song and collects their proposals for the person. It already
refuses proposals that cannot be used and keeps to the session's limits, but only a part of that is proven by a test. This
feature proves the rest and mends what the proof finds broken.

- **Window**: one track in one section; the place where one specialist may propose changes.
- **Stale proposal**: prepared on a version of the song that is no longer the current one.
- **Trial run**: the proposal is applied to a copy first; the song itself does not change.
- **Limits**: model calls per role, and model output tokens per session.

## Clarifications

### Session 2026-12-21

- Q: May a role with a tool conversation pass the calls per role? → A: Yes, as MG-611 defines; the limit is checked for
  sessions without tools (Edge Cases, FR-003).
- Q: Does a stop break off a call that is under way? → A: No; the call returns, its result is not staged, and nothing
  further starts (FR-005).
- Q: What counts as touching a window? → A: Notes added, removed or changed, by track and bar. A specialist may
  name another engine for its own track; the bars outside the window keep their notes and the record of the engine that
  wrote them (MG-2232). Any other change to a whole track is outside (FR-001).
- Q: Is product code changed? → A: Only if a check finds a gap (Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each specialist stays in its window (Priority: P1)

A person runs a session with the five generation specialists. Each one proposes changes in its own window and nowhere else,
so two of them never write over each other.

**Why this priority**: first acceptance criterion.

**Independent Test**: run the session offline and compare what every specialist's proposals touch with its window.

**Acceptance Scenarios**:

1. **Given** a song with lead, bass, drums, pad and one more part, **When** the session runs, **Then** each of the five
   specialists has exactly one window, runs in the proposal stage, and touches notes in its window only.
2. **Given** the five windows, **When** they are compared, **Then** no two are the same track in the same section.
3. **Given** a proposal that touches a bar outside the window, or a second window for a role, **When** the test reads it,
   **Then** the test fails.

### User Story 2 - A proposal that cannot be used is refused with its reason (Priority: P1)

A proposal that is stale, fails its trial run or would change nothing is marked invalid. The person never gets it as
something to approve, and can read why.

**Why this priority**: second acceptance criterion.

**Independent Test**: send one proposal of each kind beside a good one and read decisions and reasons.

**Acceptance Scenarios**:

1. **Given** a proposal prepared on an earlier version, **When** the proposals are merged, **Then** it is invalid and the
   reason names both versions.
2. **Given** a proposal for a track that does not exist, **When** they are merged, **Then** it is invalid and the reason is
   the one the trial run gave.
3. **Given** a proposal that sets what is already set, **When** they are merged, **Then** it is invalid because it has no
   effect.
4. **Given** the three together with one good proposal, **When** the session ends, **Then** only the good one waits for
   approval, and the song has not changed.

### User Story 3 - Limits hold, and a stop from elsewhere is heard (Priority: P1)

A session never makes more model calls for a role, or asks for more output tokens in all, than the person allowed. When the
person presses stop while a role is waiting for its model, no further role starts.

**Why this priority**: third acceptance criterion.

**Independent Test**: sessions with a counting stand-in for the model; a stop sent from a second thread during a call.

**Acceptance Scenarios**:

1. **Given** 0, 1 or 2 calls per role and room in the session, **When** the session runs, **Then** no role made more, and
   with 1 and 2 some role made exactly that many.
2. **Given** a limit of output tokens, **When** answers use it up, **Then** no request asks for more than what is left, no
   call is made once nothing is left, and the log says that later roles run offline.
3. **Given** a role that waits for its model, **When** a second thread asks for a stop, **Then** the session ends as
   cancelled, no further role starts, no further call is made and nothing waits for approval.
4. **Given** a session whose limit is not kept, **When** the same checks read it, **Then** they fail.

### Edge Cases

- A specialist whose track does not exist in the song: no window, a reason, no proposal.
- A role with a tool conversation may make more calls than the calls per role; its own turn limit and the session limit
  hold (MG-611). This rule stays.
- A stop that arrives after the last role: the session ends as cancelled before the merge.
- A model that reports no token use: the token limit then only bounds what each request may ask for.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each generation specialist MUST run in the proposal stage with at most one window, and its proposals MUST touch
  only that window; the engine named for the window's own track is the one exception (Clarifications).
- **FR-002**: A stale proposal, one that fails its trial run and one without effect MUST be decided "invalid" with a reason
  that says which of the three it is, and MUST NOT wait for approval.
- **FR-003**: Without a tool conversation, no role MUST make more model calls than the calls per role.
- **FR-004**: No request MUST ask for more output tokens than the session has left, and no call MUST be made when none are
  left; the change to offline work MUST be in the log.
- **FR-005**: A stop asked from another thread during a role MUST end the session as cancelled after that role, with no
  further role, call or waiting proposal.
- **FR-006**: The checks MUST reject planted sessions that break FR-001, FR-002, FR-003, FR-004 or FR-005.

### Key Entities

- **Window**: role, track, section, first and last bar.
- **Decision**: kept, conflict, invalid or over the limit, with a reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 specialists propose inside their window; 0 windows are shared.
- **SC-002**: 3 of 3 unusable proposals are invalid, each with its own reason; 1 of 1 good proposal waits for approval.
- **SC-003**: Calls per role stay at or under 0, 1 and 2 in the three sessions; the tokens asked for stay within the limit.
- **SC-004**: 20 of 20 stops from a second thread end the session as cancelled with exactly one call made.
- **SC-005**: Every planted fault is rejected.

## Assumptions

- The behaviour exists since MG-218, MG-611 and MG-614; product code changes only where a check finds a gap.
- The model is a scripted stand-in; no real model and no network is used.
