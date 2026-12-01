# Feature Specification: MG-463 Cost and token view

**Feature Branch**: `worktree-agent-a417727c7a80cfd3a` (spec directory `463-mg-463-cost-and-token-view`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-463 Cost and token view: Show actual attempts, reported vs estimated usage, remaining caps
and unknown prices. Acceptance: Unknown not zero; no budget reset via restart or provider switch."

**Design basis**: autocreator.md section 6 ("rate/cost/token budget persisted across restart"; "Unknown provider
costs/usage labeled unknown; request intent/attempt kept, conservative reservation for uncertain outcomes; explicit retry
authorization, no hidden duplicate charges"); CLAUDE.md ("rate/time/token/cost limits"; "no unauthorized spending").
Builds on the MG-485 durable provider budget ledger (session and role budgets, attempts with reservation and settlement)
and MG-494 budget renewal.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker. Scripted ledger rows only; no real provider is contacted.

- Q: What counts as "charged" for an attempt? → A: Exactly the MG-485 rule (`attemptCharge`): reported usage when the
  provider reported it, otherwise the reservation (open, uncertain or sent-and-failed attempts are charged at their
  reservation; failed-before-sending and cancelled-before-dispatch attempts count nothing). The view reuses the ledger's
  own computation so it can never disagree with admission.
- Q: How are "held" and "remaining" defined? → A: Held = the charge of attempts still reserved or dispatched; remaining =
  limit minus every charge including held reservations (the same sum the ledger admits against); never below 0.
- Q: How does the view find budget periods? → A: From the labels the workspace already records: provider audit rows,
  `budget.renewed` events (from and to labels) and any label the host passes (the studio's configured session label).
  A label with no session budget shows "no AI budget recorded".
- Q: How are costs printed? → A: Integer micro-units of the budget currency formatted exactly with up to six decimals
  (no rounding to zero), followed by the currency label and the word "estimate"; unknown costs print "unknown".
- Q: Where does the panel live? → A: A "Cost and tokens" tab of the AI composer, read-only, refreshed when shown and by
  a Refresh button.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See every recorded provider attempt and what it counted (Priority: P1)

The musician opens the cost and token view of the song's AI budget and sees each provider attempt that was recorded in
the song workspace: role, provider profile, model label, state (reserved, sent, completed, failed before or after sending,
uncertain, cancelled), tokens and cost. For each number the view says where it comes from: tokens reported by the
provider, or the worst-case reservation when the provider reported nothing (an estimate); cost estimated from the
person's configured prices, or unknown when no price exists. Nothing is invented: the view shows only recorded values.

**Why this priority**: Core of the feature: actual attempts, reported vs estimated usage, unknown prices.

**Independent Test**: Seed the ledger with completed (usage reported, priced), completed (usage reported, no price),
failed-after-send (no usage), uncertain and cancelled attempts; the view lists all of them with the exact stored numbers
and the correct source labels; unknown costs read "unknown", never 0.

**Acceptance Scenarios**:

1. **Given** an attempt whose provider reported usage, **Then** its tokens are labelled "reported" and equal the stored values.
2. **Given** an attempt without reported usage (failed after send, uncertain), **Then** its counted tokens are the
   reservation, labelled "estimate (reserved, not reported)".
3. **Given** an attempt with no price, **Then** its cost reads "unknown"; the session total says it is a lower bound and
   how many attempts have unknown cost.

---

### User Story 2 - Remaining caps (Priority: P1)

For the session budget and each role budget the view shows, per limit (requests, input tokens, output tokens, cost), the
limit, what is charged, what is held by open reservations and what remains; an unlimited dimension says "no limit"; when
any counted attempt has an unknown cost under a cost limit, the remaining cost is shown as "at most X (unknown costs not
included)" rather than a precise number.

**Why this priority**: The person needs to know how much can still be spent before deciding to resume or retry.

**Independent Test**: Seed limits and attempts; compare remaining values with an independent computation from the stored
records.

**Acceptance Scenarios**:

1. **Given** a session limit of 10 requests and 3 counted attempts, **Then** remaining requests is 7.
2. **Given** a cost limit and one attempt with unknown cost, **Then** remaining cost is labelled as an upper bound.
3. **Given** a dimension with limit 0 (unlimited), **Then** it reads "no limit" and never "0 remaining".

---

### User Story 3 - No reset by restart or provider switch (Priority: P1)

Closing and reopening the song, or switching a task to another provider, never resets what is shown as spent or
remaining. The budget belongs to the song workspace session, not to the provider or the process.

**Why this priority**: Acceptance criterion "no budget reset via restart or provider switch".

**Independent Test**: On a real workspace file, record attempts at provider A, close and reopen: identical view. Record an
attempt at provider B in the same session: totals include A and B; remaining decreases by both.

**Acceptance Scenarios**:

1. **Given** recorded attempts, **When** the workspace is closed and reopened, **Then** the view is identical.
2. **Given** attempts with two provider profiles in one session, **Then** session totals and remaining caps count both;
   a per-provider breakdown shows each profile's share.
3. **Given** a budget renewal (MG-494), **Then** the old period keeps its spending and the view names both periods.

---

### User Story 4 - The view in the composer (Priority: P2)

The AI composer shows a "Cost and tokens" panel: a budget period selector, the cap table, the attempt table and a totals
line; all values are text (no colour-only warnings); every control has an accessible name and is reachable by keyboard.
The panel only reads: it never changes limits, renews or retries.

**Independent Test**: Offscreen widget test over a real store: tables show the seeded values and labels; "unknown"
appears for unpriced attempts; accessible names present; no write happens when the panel refreshes.

### Edge Cases

- No budget recorded yet: the view says there is no AI budget in this song; nothing is shown as zero spending of a budget.
- Open (reserved or dispatched) attempts: shown as held reservations, counted against remaining caps.
- Overrun attempts (reported usage above the reservation): flagged in text.
- Currency label is shown with every cost; micro-units are formatted without rounding to zero (e.g. 0.000123 USD).
- A store read error is shown as an error with its code; no partial numbers are presented as complete.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST list every provider attempt of a budget period with role, provider profile, model label,
  state, dispatched flag, reserved tokens and cost, reported tokens and cost when known, overrun flag and failure code.
- **FR-002**: For each attempt the counted tokens MUST be labelled "reported" when the provider reported usage, else
  "estimate (reserved, not reported)".
- **FR-003**: A missing cost MUST be shown as "unknown", never as zero; totals with any unknown cost MUST be labelled a
  lower bound with the count of unknown-cost attempts.
- **FR-004**: Costs MUST be labelled as estimates from the person's prices; the view MUST NOT call them provider charges.
- **FR-005**: For the session budget and each role budget, per dimension, the view MUST show limit (or "no limit"),
  charged, held by open reservations and remaining; remaining cost under unknown costs MUST be an explicit upper bound.
- **FR-006**: All values MUST be computed from the durable ledger only, so restart and provider switches cannot change them;
  the view MUST include a per-provider-profile breakdown of the session.
- **FR-007**: Budget periods (session labels) known in the workspace MUST be listable, including renewed periods.
- **FR-008**: The view MUST be read-only: no ledger write, no renewal, no retry.
- **FR-009**: The composer panel MUST present the view with text-only states, accessible names and keyboard access.
- **FR-010**: The view MUST contain labels, opaque profile ids, codes and numbers only (no prompts, responses, keys,
  e-mail or paths).

### Key Entities

- **Budget period**: a session budget label with its limits and role budgets.
- **Attempt row**: one ledger attempt with counted values and source labels.
- **Cap row**: one budget dimension: limit, charged, held, remaining, bound flag.
- **Provider share**: totals per provider profile within the period.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test matrix, 100% of unknown costs read "unknown" and 0 are shown as zero.
- **SC-002**: 100% of displayed numbers equal an independent computation from the stored records.
- **SC-003**: After close/reopen and after a provider switch, spent and remaining values are identical / correctly
  cumulative in 100% of checks.
- **SC-004**: Refreshing the view writes 0 records.
- **SC-005**: The panel is reachable and readable by keyboard alone; every control has an accessible name.

## Assumptions

- Provider charges are not known locally; the ledger holds reported token usage and cost estimates from the person's
  prices (MG-485). The view therefore never claims an actual bill.
- The person's budget limits are configured elsewhere (MG-485/MG-494); this feature only displays them.
- Mocks and scripted ledger rows only in tests; no real provider is contacted.

## Non-goals

- Editing limits, renewing budgets, pricing tables, provider billing reconciliation, charts.
