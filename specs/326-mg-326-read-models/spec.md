# Feature Specification: MG-326 Read models

**Feature Branch**: `worktree-agent-a96623e3bc1ab1894` (spec directory `326-mg-326-read-models`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-326 Read models: Publish immutable revision-tagged read models for UI and agents. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Older snapshots remain immutable after a later commit; stale render discarded. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: ADR R3-0001 "Ownership of musical state": every component is a reader of immutable published
snapshots or a requester through the single commit path; publication happens after commit. Builds on MG-322 (service),
MG-324 (writer queue).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: On which thread do subscribers run? → A: On the publishing thread (the writer thread when published by the
  queue), outside the publisher's lock; GUI code marshals to its own thread (MG-327). Subscribers must not block.
- Q: How is "immutable" demonstrated? → A: The held model's canonical serialization (score JSON, constraints, locks,
  token) is captured before a later commit and compared byte for byte afterwards, and its envelope hash still equals
  its token's content hash.
- Q: What decides "stale" for a render? → A: The branch's current published token differs from the ticket's token
  (any newer publication, including restores with equal content, since the sequence differs).
- Q: Does publication read storage again after a commit? → A: Yes, the writer queue takes a verified snapshot of the
  committed head on the writer thread and builds the model from it; no model is built from uncommitted data.
- Q: Are read models persisted? → A: No; they are in-memory derivatives rebuilt from the store (the store is the
  authority).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What I see is exactly one version (Priority: P1)

The piano roll, the track list and an assistant reading the song each work from a published view of one exact
version, tagged with its revision token. While they work, a new version may be committed; the view they hold never
changes underneath them.

**Why this priority**: A view that mutates while being drawn or analysed produces torn, inconsistent results.

**Independent Test**: Take the published view, commit a change, and compare the held view byte for byte with its
state before the commit; a new view exists for the new version.

**Acceptance Scenarios**:

1. **Given** a held view of version N, **When** version N+1 is committed and published, **Then** the held view's
   content and token are unchanged and still verify against their content hash.
2. **Given** a commit, **When** it succeeds, **Then** a view of the new version is published after the commit, never
   before.

---

### User Story 2 - Outdated drawing is thrown away (Priority: P1)

The interface starts drawing from the current view; if a newer version is published before the drawing finishes, the
finished drawing is recognised as stale and discarded, and drawing restarts from the newer view.

**Acceptance Scenarios**:

1. **Given** a render started from view N, **When** view N+1 is published before it completes, **Then** completing the
   render reports it stale and it is discarded.
2. **Given** a render started from the current view, **When** nothing newer is published, **Then** it is accepted.

---

### User Story 3 - Views tailored to the interface and assistants (Priority: P2)

A view carries what readers need without querying storage again: branch, revision, sequence, token, plan state, the
score, constraints, locks, and a per-track summary (name, role, note count, locked, muted).

**Acceptance Scenarios**:

1. **Given** a published view, **When** read, **Then** its track summaries agree with its score.

### Edge Cases

- Publication arriving out of order (an older version after a newer one): ignored; the current view never goes back.
- A branch that has never been published: no view (explicit empty result), not an error crash.
- Subscribers notified after publication; a subscriber that throws does not stop publication to others.
- Many readers loading the current view while publications happen: each sees a complete view.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A read model MUST be an immutable value built from one verified snapshot: workspace, branch, revision,
  sequence, token, envelope (score, plan state, constraints, locks), per-track summaries, total notes, publication time.
- **FR-002**: The publisher MUST hold the current read model per branch and hand out shared, read-only references;
  replacing the current model never alters a model already handed out.
- **FR-003**: Publication MUST only move forward: a model with a sequence not greater than the current one for that
  branch is ignored (`false`).
- **FR-004**: Publication MUST happen only after the commit succeeded; the writer queue MUST publish the affected
  branch after successful commit, restore and branch creation jobs.
- **FR-005**: A render ticket MUST capture the branch and token of the model it started from; completing it MUST
  report accepted only if that token is still the branch's current token, otherwise stale.
- **FR-006**: Subscribers MUST be notified after each accepted publication with the new model; notifications never
  run while the publisher's lock is held; a throwing subscriber is isolated.
- **FR-007**: Concurrent loads and publications MUST be free of data races; every loaded model verifies (its envelope
  hash equals its token's content hash).
- **FR-008**: The read-model module MUST be part of the Qt-free core.
- **FR-009**: The publisher MUST keep only the current model per branch; older models live only as long as a reader
  holds them (no unbounded history in memory). If the post-commit snapshot fails, the commit result is unchanged and
  no model is published for it (the next successful publication supersedes).

### Non-Goals

- Studio rendering (MG-327 onward); incremental/diff read models; cross-process publication.

### Key Entities

- **Read model**: immutable view of one version of one branch.
- **Track summary**: id, name, role, channel, note count, locked, muted.
- **Publisher**: current model per branch, subscribers.
- **Render ticket**: branch + token at render start.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of held views are byte-identical before and after later commits in tests.
- **SC-002**: 100% of renders started before a newer publication are reported stale; 0 current renders are rejected.
- **SC-003**: 0 torn or unverifiable views under concurrent loading and publishing.

## Assumptions

- One publisher per workspace process; views are per branch.
- Notification order follows publication order for a given branch.
