# Feature Specification: MG-1319 Dry-run price of a role call under the real limits

**Feature Branch**: `feat/r7-g012-privacy` (spec directory `1319-mg-1319-privacy-provider-brief-adherence-report-operator-measure`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "Privacy/provider: brief adherence report, operator: measure (CAP-0033, R-IDEA-7038). AC-1: price
dry run role call real limit: dry-run price equals the real-limit price for the same mocked role call and zero requests
are dispatched. Test backlog.cap_0033.ac01_price_dry_run_role_call_real_limit [fail: prices match while the dry run
dispatches one real role call]."

**Context**: `studio role run --dry-run` (MG-688, src/mcp/studio/studio_roles.cpp) today answers `would_run` with
`cost_usd` 0 and no price. An operator who wants to know what a role call will cost before spending must run it. A real
run charged to a budget session reserves, for every provider call, a worst-case amount (input-token estimate, the
request's maximum output, and the cost from the given prices) and checks it against the session's limits. This feature
makes the dry run report that same per-call price and the session's admission verdict, computed by the same rule from
the same request, while sending nothing and reserving nothing.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Which request does the dry run price: the bare task request or the first request the tool loop would send? → A: The
  first request the tool loop would send, offered tool definitions included, because the reservation estimate counts
  them; it is built by the same code path as the real run, then not sent.
- Q: Do user prices change what a real mock run books? → A: Yes, only when `--prices` is given: both the reservation and
  the settled cost use them, labelled "estimate from user prices"; the answer stays `is_mock: true`, `live: false`, and no
  price ever turns a mock into a real model. Without `--prices` nothing changes (0 USD).
- Q: Does the dry run still need a resolvable mock or replay provider? → A: Yes; the provider is resolved and checked as
  today (offline default refused), but never called.

- Q (checked against main before the build): Does the existing no-reserve check of `budget check` match the real refusal? → A:
  No. It looks at the session's limits only, while a real reservation is also refused by the role's own budget and when
  the cost cannot be known under a cost limit. The dry run therefore asks the budget ledger itself, by the rule its real
  reservation uses, without writing.
- Q: What if `--prices` names no price for the model the role run requests? → A: Refused as a usage error that names the
  model (`studio.usage.prices`, exit 2), in the dry run and in the real run: a missing price is never shown as 0 USD.
- Q: What do prices do in a real run without `--session`? → A: Nothing is reserved there, so they change nothing; the
  answer carries a warning that says so.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Price a role call without sending it (Priority: P1)

An operator runs `studio role run <role> --task ... --provider mock:<script> --session S --dry-run`. The answer adds a
`price` block: the input tokens, output tokens and cost that the first provider call of the real run would reserve,
the session's limits and what is already used, and whether that call would be admitted. Nothing is sent, reserved or
staged.

**Why this priority**: AC-1; it lets an operator see the price before the first spend.

**Independent Test**: The same role, task, provider and session are priced by a dry run and then run for real on a copy
of the workspace; the dry-run price equals the reservation of the real run's first call, and after the dry run the mock
has received 0 requests and the ledger has no new attempt.

**Acceptance Scenarios**:

1. **Given** a session with limits and planted test prices, **When** the dry run is made, **Then** its price equals the
   real run's first reservation (tokens and cost) and the mock call count is 0.
2. **Given** a session whose remaining limit is below the call's worst case, **When** the dry run is made, **Then** it
   reports `would_refuse` with the dimension, the same verdict a real run gets before sending, and sends nothing.
3. **Given** no session, **When** the dry run is made, **Then** the price block shows the per-call worst case with
   `limits: null` and admission `no_session`.
4. **Given** a session with room left but a role budget for this role that is used up, **When** the dry run is made,
   **Then** it reports `would_refuse` and names the role's budget, as the real run is refused.

### Edge Cases

- `--prices` without the requested model's price: refused before anything is built or sent (exit 2).
- No prices given: cost is 0 USD for mock and replay (as in a real run); a non-mock provider is not possible in `role run`.
- Unknown session: refused as today (`studio.budget.no_session`, exit 9), nothing sent.
- The dry run never writes the workspace, the ledger, a proposal or the consent store.
- Stored projects replay unchanged; a run without `--dry-run` and without `--prices` gives the same answer as today
  plus only the added `first_reservation` field when it is charged to a session.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio role run --dry-run` MUST add a `price` block with `input_tokens`, `output_tokens`, `cost_usd` and
  `estimate_label` for one provider call, computed by the same reservation rule and from the same request (system text,
  task, offered tool definitions, model, maximum output) as the real run's first call, built by the same code path and
  then not sent.
- **FR-002**: When `--session` names a session, the block MUST include the session's limits, its current use and an
  `admission` of `would_admit` or `would_refuse` (with the dimension and whether the session's or the role's budget
  refuses), using the same admission rule as the real run, role budgets and unknown cost included.
- **FR-003**: `role run` MUST accept optional user prices (`--prices`, the same shape as `studio audit export`), used
  identically by the dry run's price and by the real run's reservation and settled cost (labelled with the
  existing preflight label, "cost from your prices"); without them the price is 0 USD as today, and no price makes a mock count as a real model.
- **FR-004**: The dry run MUST dispatch 0 requests and reserve 0 attempts; this is observable as the mock's request count
  and the ledger's attempt count. The request count in the answer is counted at the provider, never a fixed 0.
- **FR-005**: The real run's output MUST name its first reservation (tokens and cost) so the two can be compared.
- **FR-006**: Mocks never count as real models (`is_mock: true`, `live: false` stay); no provider call or spend in
  tests; no consent change.
- **FR-007**: Test `backlog.cap_0033.ac01_price_dry_run_role_call_real_limit` MUST compare the two prices and the
  dispatch count, and MUST fail for the planted fault (prices match while the dry run dispatches one real role call).
- **FR-008**: No metric or registry row is added (decision 325).

### Key Entities

- **Price block**: per-call tokens and cost, estimate label, session limits and use, admission.

## Success Criteria *(mandatory)*

- **SC-001**: The dry-run price equals the real first reservation in 100% of the test cases (tokens exact, cost to the
  micro-dollar).
- **SC-002**: 0 requests and 0 ledger attempts after every dry run.
- **SC-003**: The planted fault fails the test.

## Assumptions

- "Real limit" means the budget session's limits that a real run is checked against; "the same mocked role call" means
  the same role, task, provider script, session and prices.
- The run-level worst case over all turns and its upper-bound line are MG-1348 (same artifact, system actor).
- Size: about 2 hours; no split.
