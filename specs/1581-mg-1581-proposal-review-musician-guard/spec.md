# Feature Specification: Proposal review guard - partial accept, one scope confirmation, recorded choices (MG-1581)

**Feature Branch**: `feat/w1-g029-proposal-review`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-1581 (CAP-0208, proposal review, actor musician). AC-1 (AC-2 merged into it): from a proposal
with clashing parts the person can accept the parts that do not clash; they are revalidated and applied, the clashing
parts stay pending and linked, and the refusal names the bars that clash. AC-3: Regenerate from the menu and from the
toolbar shows the same scope confirmation. AC-4: when the brief and the plan disagree on a value, review shows both
values, applies the one the person chooses and records who decided. AC-5: two role edits on one cell are shown as one
conflict; the chosen edit is applied and the other is recorded as declined.

## Clarifications

### Session 2026-12-18

- Q: What is a "clashing part"? → A: One operation of the proposal's note patch (one added, removed or changed note)
  that cannot be replayed on the current version: the MG-365 conflict check of that operation alone (prepared on the
  proposal's version, checked against the current one) gives a reason (write overlap with a later change, shared note,
  lock, track), or the MG-362 checks refuse it there (lead default, reversible).
- Q: How are the clashing parts kept "pending and linked"? → A: The accept returns them as their own note patch, and a
  `proposal.partial` record stores the original proposal's patch hash, the applied part's hash, the pending part, the
  clash bars and who accepted; the pending part can be reviewed again later from that record.
- Q: Is AC-4 new work? → A: No. MG-593/MG-674 (passed) already show both values (divergence text), apply the person's
  choice and record the decisions with the actor in the `plan.llm.adopted` event; this feature adds only the ledger test.
- Q: What makes the menu and toolbar confirmations "the same"? → A: Both build the request with one Qt-free function
  (action, target, editor context, count, edit) and the toolbar's target is the first available target in the menu's
  order; both open the same preview, so the request's canonical form and the preview's target and range line are equal.
- Q: What is "one cell" for AC-5? → A: The MG-206/MG-365 write cell (track, bar). Two concurrent role edits on it give one
  conflict (the later edit deferred against the earlier); the person's choice is committed and the other edit is recorded
  as declined in a `proposal.declined` record (both role ids, the declined patch hash, the reasons, who decided).

- Q: What exact message names the clashing bars? → A: "bar 5 clashes with changes made since the proposal; 1 part(s)
  stay pending" (with "bars 2, 5 clash" for several bars); the all-clash refusal is "nothing was applied: " followed by
  that message (lead default, reversible).
- Q: How is "who decided" written in the records? → A: The `actor` field is "user" for a person, "agent:<role>" for a
  role and "system" otherwise; partial and declined records also carry the new version's id (`revision`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accept the parts that do not clash (Priority: P1)

A musician reviews a role's proposal prepared on an older version. Some of its notes are in bars someone changed since;
the rest are untouched. The musician accepts the usable parts: they are checked again on the current version and
applied; the clashing parts wait, linked to the original proposal, and the message names the bars that clash.

**Independent Test**: version 1 of a song; a proposal on version 1 changes notes in bars 2 and 5; version 2 changes bar
5; accepting the usable parts applies the bar-2 change on version 2, keeps the bar-5 part pending with the original's
hash, and the message names bar 5.

**Acceptance Scenarios**:

1. **Given** the proposal above, **When** the musician accepts the usable parts, **Then** a new version holds the bar-2
   change, the bar-5 part is returned pending, the record links both to the original's hash, and the message says
   "bar 5" clashes.
2. **Given** a proposal whose every part clashes, **When** accepted, **Then** nothing is applied and the refusal names
   the clashing bars.
3. **Given** a proposal with no clash, **When** accepted, **Then** all of it is applied and nothing stays pending.

---

### User Story 2 - The same scope confirmation from menu and toolbar (Priority: P2)

Regenerate from the right-click menu and from the toolbar open the same preview for the same editor context.

**Independent Test**: for one editor context, the menu path (the first available target) and the toolbar path give
requests with equal canonical forms (same seed) and the same target and range line.

**Acceptance Scenarios**:

1. **Given** a selection, **When** Regenerate is started from the toolbar, **Then** its target is the menu's first
   available target and its request equals the menu's.
2. **Given** no target available, **When** the toolbar is used, **Then** nothing opens and the reason is given.

---

### User Story 3 - Brief and plan disagree (Priority: P2)

Already delivered (MG-593/MG-674): both values are shown, the chosen one applied, the decision recorded with the actor.
A ledger test proves it.

**Acceptance Scenarios**:

1. **Given** a brief at 84 BPM in 3/4 and a plan at 140 BPM in 4/4, **When** the person adopts the plan's tempo, **Then**
   the notice shows both tempos, the adopted plan uses 140 BPM and 3/4, and the record names the person as the actor.

---

### User Story 4 - Two role edits on one cell (Priority: P1)

Two roles edit the same track bar. Review shows one conflict; the musician picks one; it is applied and the other is
recorded as declined.

**Acceptance Scenarios**:

1. **Given** two role edits on Bass bar 3, **When** reviewed, **Then** exactly one conflict names both.
2. **Given** the person chooses the second edit, **When** applied, **Then** the new version holds the second edit only,
   and a declined record names the first edit, its patch hash and the person.

### Edge Cases

- A usable part that fails revalidation on the current version: nothing is applied; the refusal names the issue.
- An unknown chosen edit id is refused before anything is stored.
- A moved head between check and commit is refused as stale by the workspace (nothing retried).
- A pending part is never applied or resent automatically; only the person reviews it again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Splitting a proposal MUST classify every operation as usable or clashing per the clarification and list the
  1-based bars of the clashing ones.
- **FR-002**: Accepting usable parts MUST revalidate them on the current version (MG-362), commit them as the person in
  one version, and write one `proposal.partial` record (original hash, applied hash, pending part, clash bars, actor); the version
  and the record are stored together, so a refused commit leaves no record.
- **FR-003**: With clashes, the result MUST hold the pending part and the message of the clarification naming the
  clashing bars; with every part clashing nothing is applied (`review.all_clash`, "nothing was applied: " + that message).
- **FR-004**: Menu and toolbar MUST build the request with one shared function; the toolbar's target MUST be the first
  available target in the menu order.
- **FR-005**: Concurrent role edits on one write cell MUST appear as one conflict naming both edits.
- **FR-006**: Choosing one edit MUST commit it (revalidated on the current version) and write one `proposal.declined`
  record (chosen, declined, declined patch hash, reasons, actor), stored together with the version; unknown ids are refused (`review.unknown_edit`).
- **FR-007**: AC-4 is met by MG-593/MG-674; only its ledger test is added.

### Key Entities

- **Clash split**: usable patch, clashing patch, clash bars, original hash, message.
- **Partial record**: `proposal.partial` event (source hash, applied hash, pending part, clash bars, actor, revision).
- **Cell conflict**: first and second edit ids, reasons.
- **Declined record**: `proposal.declined` event (chosen, declined, declined hash, reasons, actor, revision).

## Success Criteria *(mandatory)*

- **SC-001**: For the fixture, 1 usable part applied, 1 clashing part pending, bar 5 named, 1 partial record.
- **SC-002**: Menu and toolbar requests are equal in canonical form (1 of 1).
- **SC-003**: Two role edits on one cell give 1 conflict; after the choice, 1 version with the chosen edit and 1
  declined record.
- **SC-004**: The brief/plan choice is recorded with actor "user" (1 of 1).

## Assumptions

- Proposals under review are MG-362 note patches with the version they were prepared on.
- The person's acceptance is a manual edit by the person (approval stays the person's compare-and-commit).
