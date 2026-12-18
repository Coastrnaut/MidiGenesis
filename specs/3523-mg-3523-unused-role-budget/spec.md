# Feature Specification: Roles still working get the budget another role left (MG-3523)

**Feature Branch**: `feat/mg-3521-3523`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "Roles still working get the budget another role left (source RP-557). AC-1: when a role ends under its share, the rest is added to the roles that still work, in a fixed order that is written down. AC-2: the total cap is never passed: the worst case of every request is reserved first (mock adapter, 0 sends). AC-3: the result shows each role's first share, its use and what moved."

Ledger scope: "After the 1000 features in order. The comparison study itself will not run."

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: How is the share mode turned on? → A: By the caller of the parallel role batch (a batch option); no new CLI flag or setting in this feature, and no caller turns it on by default.
- Q: When is a call counted as used? → A: When its reservation is granted (a call is never given back); tokens count as used when the request settles (reported tokens, or the whole reservation when none are reported).
- Q: What happens to the unused part of a reservation that settles after its role has ended? → A: It is not moved and not given back to any role; it stays unused under the total. (Within this batch a role's requests settle before the role ends, so this only covers a request left open by a failure.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Unused budget moves to the roles still working (Priority: P1)

A person runs several roles at once on one shared budget (a call limit and a token limit) and turns on per-role shares. Each role starts with an equal share. A role that finishes early under its share hands what it did not use to the roles that are still working, so a slow role is not cut short while budget sits unused.

**Why this priority**: it is the feature: without it a fixed share leaves budget unused while a later role is refused.

**Independent Test**: three roles on the mock adapter, a limit of 10 calls; role A ends after 1 call; roles B and C each receive part of A's rest by the written rule and can make more calls than their first share.

**Acceptance Scenarios**:

1. **Given** three roles in plan order A, B, C and a limit of 10 calls, **When** shares are turned on, **Then** the first shares are 4, 3, 3 (10 divided by 3 is 3, the remainder 1 goes to the first role in plan order).
2. **Given** A ends having used 1 of its 4 calls while B and C still work, **When** A ends, **Then** A's rest of 3 is split between B and C: 1 each, then the remainder 1 to B (the first still working in plan order), so B's share becomes 5 and C's 4.
3. **Given** a role ends while no other role is still working, **When** it ends, **Then** its rest moves nowhere and stays unused.
4. **Given** a role that has already ended, **When** a later role ends, **Then** the ended role receives nothing.

---

### User Story 2 - The total cap is never passed (Priority: P1)

Moving budget between roles never lets the batch spend past its total. Every request reserves its worst case (one call and its input estimate plus its maximum output tokens) against its role's share and against the total before anything is sent; a request over either is refused and nothing is sent.

**Why this priority**: the caps are hard; a share mode that could overspend is not acceptable.

**Independent Test**: on the mock adapter, a role whose next request's worst case is over its share is refused with the role-share code and the mock records 0 sends for it; across a planted batch the total of reserved and used tokens never passes the token limit.

**Acceptance Scenarios**:

1. **Given** a role with 2 calls left in its share, **When** it asks for a third, **Then** the request is refused (`budget.role_share`) and the adapter is not called.
2. **Given** a token limit of 1000 and two roles of 500 each, **When** a role asks for a request of worst case 600, **Then** it is refused before the send even though the total has room, and the role's share is not changed.
3. **Given** a request that fits the role's share but not the total (another role holds open reservations), **When** it is asked for, **Then** it is refused with the existing shared-budget code and nothing is sent.
4. **Given** a role ends while one of its requests is still reserved, **When** its rest is moved, **Then** the open reservation stays charged to it and is not moved.

---

### User Story 3 - The result shows the shares (Priority: P2)

After the batch, the person sees for each role its first share, what it used, what moved in and out, and its final share, with the order and the rule written down, so the movement can be checked by hand.

**Why this priority**: without the record the movement cannot be audited.

**Independent Test**: the batch report of the planted batch carries the share block; the numbers add up (first share + moved in - moved out = final share; the sum of final shares equals the limit).

**Acceptance Scenarios**:

1. **Given** a batch with shares on, **When** it ends, **Then** its report holds the plan order, the rule text and one entry per role with key, role, first share, used, moved in, moved out and final share, per limited dimension.
2. **Given** a batch with shares off, **When** it ends, **Then** its report is unchanged from today (no share block).

### Edge Cases

- A dimension without a limit (0 = unlimited) has no shares; only limited dimensions (calls, tokens) are shared.
- More roles than units (3 calls, 5 roles): first shares 1, 1, 1, 0, 0; a role with a share of 0 is refused at its first request unless budget moves to it.
- A role that fails, is cancelled or runs out of budget ends like any other role: its rest moves.
- A role's use after its reported usage settles below the reservation: the difference returns to that role's share (it is still its own until it ends).
- Time (wall clock) is not shared: it stays one batch limit.
- Cancelling the batch: requests after the cancel are refused as today; roles that end still hand on their rest, which can only be refused; the report shows the final state.
- A request made with the mode on from outside any role (for example from a thread a role started itself) is refused with `budget.role_share` and nothing is sent.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Per-role shares MUST be off by default; with them off, batches, budgets, refusals and reports MUST be exactly as before.
- **FR-002**: With shares on, each role of the batch MUST get a first share of each limited dimension (calls, tokens): the limit divided by the number of roles, rounded down, plus one unit each for the first roles in plan order until the remainder is used up. The sum of first shares MUST equal the limit.
- **FR-003**: Before every send a request MUST reserve its worst case (one call; its input estimate plus its maximum output tokens) against its role's share; when the role's remaining share (share minus used minus open reservations) is below that worst case in any limited dimension, the request MUST be refused with code `budget.role_share`, naming the dimension, the share and the request, and nothing MUST be sent.
- **FR-004**: The existing total check MUST still apply to every request after the role check; a request over the total MUST be refused with the existing code and nothing sent. The total MUST never be passed.
- **FR-005**: When a role ends (any outcome), its rest (share minus used minus open reservations, never below 0) MUST be moved to the roles still working: split evenly, rounded down, then one unit each to the roles still working in plan order until the remainder is used up. A role is still working until its work has returned, including a role waiting for a free worker. Roles already ended MUST receive nothing; with no role still working nothing moves and the rest is reported as stranded (unused under the total).
- **FR-006**: The rule and the order of FR-002 and FR-005 MUST be written into the batch's report as text and as the plan order of roles, together with the order in which the roles ended (the moves depend on it when several roles run at once).
- **FR-007**: The batch report MUST carry, with shares on, one entry per role and limited dimension: key, role, first share, used, moved in, moved out, final share and stranded; first share + moved in - moved out MUST equal the final share, and the final shares MUST sum to the limit.
- **FR-008**: The share mode MUST add no outbound path, resend nothing and never switch provider or key; a refused request is not retried by the mode.
- **FR-009**: The mode MUST be turned on only by the caller of the batch; no caller turns it on by default and no CLI flag or setting is added.
- **FR-010**: A call MUST count as used when its reservation is granted; tokens MUST count as used when the request settles (reported tokens, or the whole reservation when none are reported). The unused part of a reservation that settles after its role ended MUST NOT be moved to any role.

### Key Entities

- **Role share**: per role and limited dimension: first share, used (settled), open reservations, moved in, moved out, final share, ended or still working.
- **Share block of the batch report**: plan order of roles, the rule text, the role shares.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted three-role batch, a role ending under its share hands its whole rest to the roles still working by the written rule (checked number for number), and a later role completes a request it could not have made on its first share.
- **SC-002**: Across the planted batches (mock adapter), the total of used and reserved calls and tokens never passes the limits, and every refused request records 0 sends.
- **SC-003**: For every role in the report, first share + moved in - moved out = final share, and the final shares sum to the limit.
- **SC-004**: A batch with shares off gives a report byte-identical to one made before this feature (same digest).

## Assumptions

- The parallel role batch (MG-373) and its shared budget are the place for shares; the sequential coordinator keeps its existing fair-share rule.
- A "role" here is one job of the batch (its plan key); two jobs of the same role name have separate shares.
- Cost in money is not a dimension of the shared batch budget today; it is not added.
- The comparison of fixed against adaptive shares (RP-557's study) is not run by this feature.
