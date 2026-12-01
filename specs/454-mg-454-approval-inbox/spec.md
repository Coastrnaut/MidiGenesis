# Feature Specification: MG-454 Approval inbox

**Feature Branch**: `454-mg-454-approval-inbox`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-454 Approval inbox: List actionable proposals sorted by stage and musical scope. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Approve/reject/compare accessible and durable. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-453. The durable song sessions already record plans, tasks,
stored candidates and the person's decisions (guided, collaborative and autonomous modes), but each mode shows its own
pending work and there is no single place listing everything that waits for the person. This feature adds an approval
inbox: one list of every plan not yet approved, every stored candidate of a task waiting for approval that the person
has not decided, and every collaborative milestone in review, across sessions, sorted by stage and musical scope. Each
entry names its real records (session, task, role, bars, tracks, source and model label, mock or not, stale or not).
Approve, reject and compare act on the selected entry; approve and reject are the existing durable mode decisions,
made only by the person; compare reads stored candidates and changes nothing. The inbox itself stores nothing: it is
a view of durable records.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which song branch does approving a candidate change? → A: The session's own branch (main for guided sessions, the session draft for collaborative and autonomous ones), exactly as each mode's existing patch decision does; promotion to main stays the separate person-only promote action.
- Q: When does a candidate count as "decided"? → A: When a patch decision of the session names it, or its task has left the waiting-approval state; such candidates are not listed.
- Q: Is a rejected plan still listed? → A: Yes, until a plan approval is recorded for the current plan; the row shows the last decision.
- Q: What does "stale" mean here? → A: The candidate's recorded base version is no longer the head of the session's branch; approval is then refused by the existing compare-and-commit, rejection stays possible.
- Q: What is compared? → A: Exact note changes by content (only in A, only in B, in both) and the stored symbolic measures of base, A and B; nothing is played or stored.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See everything waiting, in musical order (Priority: P1)

The musician opens the inbox and sees the plans to approve first, then the foundation, section, arrangement and review
work, each section's candidates in bar order, with plain-language rows such as "Patch - bass_specialist - bass@s01 -
bars 1-4, Bass. Source: scripted test result (mock)".

**Why this priority**: Acceptance - actionable proposals sorted by stage and musical scope.

**Independent Test**: With two sessions and three candidates over two section tasks, the order and the row fields equal
a hand-written oracle; decided candidates and closed sessions are not listed.

**Acceptance Scenarios**:

1. **Given** an unapproved guided plan and candidates for bass in bars 5-12 and bars 1-4, **Then** the plan comes first, then bars 1-4 then bars 5-12.
2. **Given** a candidate prepared before the song changed, **Then** its row says it is stale.

---

### User Story 2 - Approve or reject durably (Priority: P1)

The musician approves a plan, approves one candidate and rejects another, from the keyboard. Each decision is a stored
decision record; approving a candidate makes the song version equal to that candidate through the person's
compare-and-commit; the inbox refreshes; after reopening, the same items remain and the decisions are listed.

**Why this priority**: Acceptance - approve/reject durable.

**Independent Test**: Decisions are stored once with rationale; agents and the system are refused; an entry decided
elsewhere is refused as gone; a stale candidate cannot be approved (the song is unchanged) but can be rejected.

---

### User Story 3 - Compare candidates (Priority: P2)

The musician compares the selected candidate with another candidate of the same task, or with its base version, and
sees the exact differing changes and the symbolic measures side by side (unknown values shown as unknown).

**Independent Test**: The comparison of two fixture candidates lists exactly one change only in A and one only in B and
stores nothing; candidates prepared against different versions are refused.

### Edge Cases

- No sessions or nothing waiting: "Nothing is waiting for your decision."
- A session whose records cannot be read is reported as a note, not hidden and not fatal.
- Read-only workspace: listing and compare work; decisions are refused with nothing stored.
- Revise is not offered for milestones.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The inbox MUST list unapproved plans of guided and collaborative sessions, undecided stored candidates of tasks waiting approval, and collaborative milestones in review, for every active, paused or interrupted session.
- **FR-002**: Items MUST be sorted by stage (plan, foundation, sections, arrangement, review, approval), then scope (whole song first, then first bar), then task order, then creation time.
- **FR-003**: Each item MUST carry session, mode, branch, stage, region bars, tracks touched, role, task, candidate, provider profile, model label, mock flag, change counts and stale state, and a full text description that does not depend on colour.
- **FR-004**: Approve and reject MUST use the existing mode decisions (plan decision, the person's compare-and-commit of a candidate on the session's branch, milestone decision) and be refused for anyone but the person.
- **FR-005**: Deciding an item that is no longer waiting MUST be refused with nothing stored.
- **FR-006**: Compare MUST report the changes only in one candidate, only in the other and in both, and base/A/B symbolic measures, storing nothing.
- **FR-007**: The inbox MUST be rebuilt only from durable records, so reopening shows the same items and decisions.
- **FR-008**: The inbox panel MUST offer approve, reject and compare by keyboard with spoken names and a status line describing each result.

### Non-functional Requirements

- **NFR-001**: No provider request, dispatch intent or attempt is created by listing, comparing or deciding.
- **NFR-002**: Core part has no Qt and no network.

### Non-goals

- Audition (MG-497..511 compare/audition), proposal detail (MG-455), corrections (MG-456), milestone definition (MG-458).

### Key Entities

- **Inbox item**: one waiting plan, candidate or milestone with its records and stage.
- **Candidate comparison**: two sides, patch differences and measures.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Inbox order and fields equal the oracle for the fixture (0 differences).
- **SC-002**: 100% of decisions are stored and survive reopen; 0 decisions accepted from agents or the system; 0 song changes from a stale approval.
- **SC-003**: Compare stores 0 records and reports the exact differing changes.
- **SC-004**: Every inbox control is reachable by keyboard and has a spoken name.

## Assumptions

- Stage of a task follows its kind (form/harmony/motif: foundation; bass/rhythm: sections; orchestration/expression: arrangement; review: review).
- The guided, collaborative and autonomous mode decisions are reused unchanged; their existing tests remain the
  regression proof.
- The inbox panel is standalone; the Studio 2.0 shell hosts it later.
