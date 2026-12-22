# Feature Specification: MG-3080 Review bundled RR19-0014: honest cost cells in the audit export

**Feature Branch**: `feat/r7-g032-export`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3080 Review bundled RR19-0014 (studio audit export cost cells). Ledger acceptance: Unpriced charges only have an upper bound if there is a defensible reservation ceiling. Zero approvals makes cost per approval undefined; no new call or observed saving. Entry `studio audit export`."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read what a session cost, and how sure that number is (Priority: P1)

An operator exports a recorded session audit with `studio audit export` and reads the cost block of the result. For every call they see whether its cost is known (from their own prices and the usage the provider reported), bounded above (unknown, but a reservation ceiling they recorded for that call limits it), or unbounded (unknown and nothing limits it). The session's total is given as the known part, and as an upper bound only when every unknown call has a ceiling.

**Why this priority**: an unknown cost shown as a number, or a bound made up from a guess, misleads the person about what they spent. This is the core of the acceptance.

**Independent Test**: export planted audits whose every cost cell has a hand-written expected value (the answer key) and compare each cell.

**Acceptance Scenarios**:

1. **Given** an audit with mock calls only, **When** it is exported, **Then** every call's basis is known, the known total is 0 USD and the upper bound equals it.
2. **Given** an audit with a cloud call whose model the person priced and whose usage was reported, **When** it is exported with those prices, **Then** that call is known and its cost is the priced usage.
3. **Given** an audit with a cloud call that has no price, **When** it is exported without a reservation ceiling for it, **Then** the call is unbounded, the session upper bound is null and the result says why.
4. **Given** the same audit and a reservation ceiling for that call, **When** it is exported, **Then** the call's basis is upper bound with the ceiling as its bound, and the session upper bound is the known total plus the ceiling.
5. **Given** any audit, **When** it is exported, **Then** the preflight input estimate is never used as a bound.

---

### User Story 2 - Cost per approval only when it means something (Priority: P1)

The operator reads the cost per approval (an approval is an accepted output recorded in the audit). With zero approvals the cost per approval is undefined: it is null with the reason "no approvals", never 0 and never the total. With an unknown cost it is null with the reason "cost unknown", and an upper bound per approval is given only when the session upper bound exists.

**Why this priority**: dividing by zero approvals, or reporting a per-approval number built from unknown costs, is the second half of the acceptance.

**Independent Test**: planted audits with and without an accepted output, with known and unknown costs.

**Acceptance Scenarios**:

1. **Given** an audit with no accepted output, **When** it is exported, **Then** approvals is 0, cost per approval is null with reason "no approvals" and the per-approval upper bound is null.
2. **Given** an audit with one accepted output and only known costs, **When** it is exported, **Then** the cost per approval equals the known total.
3. **Given** one accepted output and an unknown cost with a ceiling, **When** it is exported, **Then** the cost per approval is null with reason "cost unknown" and the per-approval upper bound is the session upper bound.

---

### User Story 3 - The review makes no call and claims no saving (Priority: P2)

The export is a review of what was recorded. It sends nothing, spends nothing and reports no saving, and the JSON-lines file it writes is byte-for-byte what it wrote before this feature.

**Independent Test**: the shipped studio host exports the MG-677 audit; the file equals the committed golden, and the result carries the cost block and no saving field.

**Acceptance Scenarios**:

1. **Given** the MG-677 recorded audit, **When** it is exported, **Then** the output file equals the committed golden and the result holds a cost block.
2. **Given** any export, **When** the result is read, **Then** it holds no field that names a saving, and no provider was contacted.

### Edge Cases

- A reservation ceiling for a call whose cost is already known: ignored for that call (the known cost stands) and counted as unused.
- A ceiling for a sequence number that is not in the audit: refused as a usage error (exit 2) so a typo is never silently dropped.
- A negative or non-number ceiling, or a ceiling given twice for one call: refused as a usage error (exit 2).
- An empty audit: no calls, totals 0, approvals by the accepted score as usual.
- Failed calls with no usage reported and no price: unbounded, as any other unknown call.

## Clarifications

### Session 2026-12-21

- Q: What makes a reservation ceiling defensible? → A: Only a ceiling the person states for a call by its sequence number, taken from the reservation their budget booked for it (the worst case the budget held before the send). The preflight character estimate of input tokens is not a ceiling, because recorded calls exceeded it by up to about 20 %.
- Q: How are approvals counted? → A: An approval is an accepted output recorded in the audit: 1 when the audit holds an accepted score, else 0.
- Q: Does the new block change the exported file? → A: No. It is added only to the command's result; the JSON-lines file keeps its bytes.
- Q: How exact are the USD numbers? → A: Plain sums of the per-call figures with no rounding; the check compares them within 1e-9 USD.
- Q: Is a failed call that reported no usage counted as known at 0? → A: No. A failed cloud or local call with no reported usage is unknown like any other; only mock and replay calls are known at 0 without usage.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The `studio audit export` result MUST hold a cost block with: the known total (sum of the costs that are known), the counts of known, upper-bounded and unbounded calls, the counts of ceilings used and unused, one entry per call with its sequence number, basis (known, upper_bound or unbounded) and its cost or bound, the session upper bound, approvals, cost per approval with its reason when null, and the per-approval upper bound.
- **FR-002**: A call's cost is known when it is a mock or replay call (0 USD) or when the person's price for its model and its reported usage give a cost; any other call (failed calls included) is unknown. Totals are plain sums with no rounding.
- **FR-003**: An unknown call MUST have an upper bound only when the person gave a reservation ceiling for that call; otherwise its basis is unbounded and its bound is null. No other source (preflight estimate, declared output limit, other calls) may make a bound.
- **FR-004**: The session upper bound MUST be the known total plus every unknown call's ceiling, and null when any unknown call is unbounded; when it is null the block names the unbounded calls' count.
- **FR-005**: With zero approvals the cost per approval and the per-approval upper bound MUST be null, with reason "no approvals".
- **FR-006**: With approvals and any unknown call the cost per approval MUST be null with reason "cost unknown"; the per-approval upper bound is the session upper bound divided by approvals when that bound exists, else null.
- **FR-007**: Ceilings are given as an optional parameter list of at most 4096 (sequence number, USD ceiling) entries; more entries, an unknown sequence number, a negative or non-number ceiling or a repeated sequence number MUST be refused with a usage error (exit 2) and nothing written.
- **FR-008**: The export MUST make no provider call, spend nothing, write no saving field and leave the JSON-lines file bytes unchanged.

### Key Entities

- **Call cost cell**: sequence number, basis, cost (known) or bound (upper_bound) or nothing (unbounded).
- **Cost block**: the known total, unknown count, unbounded count, ceilings used and unused, session upper bound, approvals, cost per approval with reason, per-approval upper bound, and the call cells.
- **Reservation ceiling**: the person's stated worst case for one call, from their budget reservation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Across the planted audits, 100% of the cost cells equal the answer key.
- **SC-002**: Each planted fault (an unpriced call given a bound without a ceiling, a cost per approval at zero approvals, a saving field in the result, a known total that counts an unknown call) is rejected by the check: 4 of 4.
- **SC-003**: The MG-677 export file equals its committed golden byte for byte after the change.
- **SC-004**: The review sends 0 requests and spends 0 USD.

## Assumptions

- The person's budget reservation for a call is available to them as a USD amount per call; the export does not read the budget journal itself (it would take the journal's write lock), so the person passes the ceilings.
- Costs are in USD as the person's prices are; no currency conversion.
- One accepted score per audit, as the audit format records it.
