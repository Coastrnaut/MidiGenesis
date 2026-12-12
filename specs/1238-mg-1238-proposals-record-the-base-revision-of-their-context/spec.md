# Feature Specification: Proposals record the base revision of their context

**Feature Branch**: `feat/mg-1226-1239-workspace`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1238. A proposal records the base revision of the context it read (chord track, key,
form); at commit a context-stale proposal is flagged or refused with the changed bars named. AC-1: bass proposal based
on rev 3, chords rewritten in rev 4: refused (or flagged) naming the changed bars. AC-2: bass proposal based on rev 3,
rev 4 renamed another track only: no finding."

## Clarifications

### Session 2026-12-12

Resolved by the agent with reversible defaults (no owner question, per the standing autonomy rule):

- Q: Should a context-stale proposal be flagged and committed, or refused? → A: Refused with `ws.proposal.context_stale` naming the bars (the conservative of the two options the acceptance row allows).
- Q: How is a note "inside the proposal's bars" decided? → A: By its start tick in [scope begin, scope end); the same rule as the MG-1059 scope check.
- Q: When does a chord count as changed? → A: When the chord events overlapping a bar differ in start, length, symbol, root, pitch classes or bass between the base and the head; the bar is reported 1-based.
- Q: Which tracks are in the read set by default? → A: Only the proposal's own scope tracks (as `scope`); a caller may add other tracks it read (reported as `track`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A proposal knows what it read (Priority: P1)

An assistant proposes a new bass line for bars 9-16. The bass was written against the chords, key and form of the
version it saw (its base revision). Meanwhile the person rewrote the chords under bars 9-16. Accepting the old bass
line now would silently put it against chords it never saw. The proposal must carry the revision of the context it
read, and acceptance must find that the context changed and name the bars.

**Why this priority**: a silent commit of a bass line against changed chords is the planted failure.

**Independent Test**: make a bass proposal on version 3, rewrite the chords of bars 9-16 in version 4, then evaluate
and accept the proposal.

**Acceptance Scenarios**:

1. **Given** a bass proposal for bars 9-16 based on version 3, **When** version 4 rewrites the chords under bars 9-16
   and the proposal is accepted, **Then** acceptance is refused with `ws.proposal.context_stale` and the message names
   the changed chord bars (for example "chords bars 9-12"); nothing is stored.
2. **Given** the same proposal, **When** its context is checked against version 4, **Then** the finding lists kind
   `chords`, the 1-based bars that changed and the base and head revisions.

---

### User Story 2 - An unrelated change is not a context change (Priority: P1)

**Why this priority**: flagging every head move (the planted failure) would make proposals useless after any edit.

**Independent Test**: make the bass proposal on version 3; version 4 only renames another track; check the context.

**Acceptance Scenarios**:

1. **Given** a bass proposal based on version 3, **When** version 4 only renames the drum track, **Then** the context
   check reports no finding.

### Edge Cases

- A key change, a tempo or meter change, or a moved section boundary inside or before the proposal's bars is a
  context change (kinds `key`, `meter`, `form`), named with the bars affected.
- A renamed section (same boundaries) or a renamed track is not a context change.
- A change to the proposal's own tracks inside its bars is a context change of kind `scope`.
- A chord change entirely outside the proposal's bars is not a context change.
- A proposal prepared on another branch is compared the same way (FR-008).
- A proposal whose recorded base revision no longer exists, or whose recorded token does not match it, is refused
  (`ws.proposal.base`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A scoped proposal MUST record its context: the base revision id and token it was prepared against, its
  scope (tracks and bar range) and its read set (chords, key, meter and tempo, form, plus any other tracks it read).
- **FR-002**: The context check MUST compare the base revision with the branch head and report each change inside the
  read set as a finding with a kind (`chords`: chord events; `key`: the key or a key change; `meter`: a meter or tempo
  change; `form`: a section boundary added, removed or moved; `scope`: notes of the proposal's own tracks; `track`:
  notes of another read track), the 1-based bars affected (ascending, unique) and the tracks affected.
- **FR-003**: Only changes that overlap the proposal's bars count for chords, scope and read tracks; key, meter/tempo
  and form changes count when they take effect before the proposal's last bar.
- **FR-004**: Track names and section labels are not part of the read set.
- **FR-005**: Accepting a proposal whose context check has any finding MUST be refused with `ws.proposal.context_stale`
  naming each finding's kind and bars; nothing is stored.
- **FR-006**: When the head has not moved, the context check reports no finding.
- **FR-007**: For `key`, `meter` and `form` findings the bars are those bars, counted from the first bar of the
  song up to the proposal's last bar, at which the base and head differ (for a key or meter change, the bar where the
  change takes effect, clipped to bar 1 when it precedes the song; for a section boundary, the boundary bar).
- **FR-008**: The base revision may belong to any branch; the check compares the two versions' music and needs no
  ancestry between them.

### Key Entities

- **Proposal context**: base revision id and token, scope, read set.
- **Context finding**: kind, bars (1-based, ascending), tracks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The chord rewrite of bars 9-12 under a bars 9-16 bass proposal yields exactly the chord bars 9-12 in the
  finding and the refusal; a silent commit fails the check.
- **SC-002**: A track rename yields 0 findings; flagging any head move fails the check.

## Assumptions

- The existing whole-head refusal (`ws.service.stale`) stays the default acceptance; this feature adds the context
  record and check, and MG-1239 adds acceptance of a stale but disjoint proposal.
- "Refused" is chosen over "flagged" for the commit path (both are allowed by the acceptance row; refusal is the
  conservative choice).
