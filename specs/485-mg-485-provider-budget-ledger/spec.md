# Feature Specification: MG-485 Provider budget ledger

**Feature Branch**: `worktree-agent-afb2dbbf6867cc385` (spec directory `485-mg-485-provider-budget-ledger`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-485 Provider budget ledger: Persist session and per-role reservations, attempts, actual/estimated usage and failure states in the workspace (new numbered migration 0002, never editing 0001; persistence through the workspace store/writer queue). Acceptance: concurrent calls cannot overspend the configured reservation; restart retains usage. Preserve existing MG-176 in-memory budget behaviour and approved Round 3 decisions (unknown cost labelled unknown, conservative reservation for uncertain outcomes, no hidden duplicate charges, no real provider calls)."

**Design basis**: autocreator.md section 5 (commit protocol step 1: commit attempt ID and budget reservation before a
request; a crash around dispatch is conservatively uncertain) and section 6 (rate/cost/token budget persisted across
restart; unknown usage labelled unknown; conservative reservation for uncertain outcomes; explicit retry, no hidden
duplicate charges). Builds on MG-176 (in-memory budget decorator), MG-482 (unified provider factory), MG-484 (role
routing) and the workspace service/store/writer queue (MG-319, MG-322..324).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Does a session budget link to the orchestration sessions table? → A: No; it carries an opaque session label
  (1..64 bytes) so studio entry points without an orchestration task can use it; task linkage is left to MG-357..360.
- Q: What does "reservation" contain? → A: One request plus the MG-176 worst-case input tokens, the request's maximum
  output tokens and, when a price is known, the worst-case cost in integer micro-units; held until settlement.
- Q: How is overspend prevented across threads and processes? → A: Admission reads current charges and open
  reservations and inserts the attempt inside one write transaction (the workspace's single writer: in-process
  through the writer queue, across store handles through the store's exclusive write transaction).
- Q: What happens when the provider reports more usage than reserved? → A: Actual usage is charged and the attempt
  is flagged overrun; the ledger never hides it, and later reservations see the exhausted limit and are refused.
- Q: Is recovery automatic on open? → A: Recovery is an explicit call made by the host at open (marks open attempts
  uncertain); it never sends, retries or re-reserves.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A spending limit that holds under parallel work (Priority: P1)

The musician sets a limit for an AI session (for example 20 requests and a cost ceiling) and smaller limits for
individual roles (for example the arranger may use at most 5 requests). Several roles then work at the same time.
Before any request leaves the application, its worst-case usage is reserved against the role limit and the session
limit in one durable step. When the limit would be crossed, the request is refused before it is sent, so the sum of
all reservations and charges never exceeds what the musician configured, no matter how many calls race.

**Why this priority**: Overspending is a real-money harm; the acceptance criterion names it first.

**Independent Test**: Many threads reserve concurrently against one session and two role limits; afterwards the
number of admitted attempts equals exactly what the limits allow and the stored totals never exceed any limit.

**Acceptance Scenarios**:

1. **Given** a session limit of N requests and 4N concurrent reservation attempts, **When** all finish, **Then**
   exactly N are admitted, the others are refused with a budget-exceeded reason, and nothing refused was sent.
2. **Given** a role limit smaller than the session limit, **When** that role's calls race, **Then** the role limit
   binds and other roles can still use the remaining session budget.
3. **Given** a cost limit and a model whose price is unknown, **When** a reservation is requested, **Then** it is
   refused because the cost cannot be bounded (the cost is labelled unknown, never zero).

---

### User Story 2 - Usage survives closing the application (Priority: P1)

The musician closes MidiGenesis in the middle of a session and reopens it days later. The session and role limits,
every attempt with its reserved and actual usage, and every failure state are still there; the remaining budget is
exactly what it was, and nothing is sent automatically on reopen.

**Why this priority**: The second acceptance criterion; without it a restart silently resets spending limits.

**Independent Test**: Record attempts in a real workspace file, close it, reopen it and compare the totals and
attempt states.

**Acceptance Scenarios**:

1. **Given** a session with completed, failed and refused attempts, **When** the workspace is closed and reopened,
   **Then** the totals, per-role totals and each attempt's state and usage are identical.
2. **Given** an attempt that was reserved or dispatched when the application stopped, **When** the workspace is
   reopened and recovery runs, **Then** that attempt is marked uncertain and keeps its full reservation as charged.

---

### User Story 3 - Honest accounting of every outcome (Priority: P2)

Each attempt ends in one recorded state: completed with reported usage, completed without usage (usage unknown,
charged at the reservation), failed before sending (reservation released), failed after sending (charged at the
reservation unless usage was reported), uncertain (charged at the reservation) or cancelled. A retry is a new
attempt with its own reservation, never a hidden second charge.

**Acceptance Scenarios**:

1. **Given** an attempt with reported usage below its reservation, **When** it is settled, **Then** the actual usage
   is charged and the difference becomes available again.
2. **Given** a provider that reports more usage than was reserved, **When** it is settled, **Then** the actual
   usage is charged, the overrun is recorded, and further reservations are refused while the limit is exhausted.
3. **Given** a failure that happened before sending (consent, validation, cancellation before dispatch), **When**
   it is settled, **Then** the reservation is released and no request is counted.

### Edge Cases

- Settling an attempt twice, or settling an unknown attempt: refused (the first settlement stands).
- A limit of zero in a dimension means "unlimited" for that dimension, as in MG-176; a negative limit is refused.
- A role budget whose own limit exceeds the session limit: allowed, but the session limit still binds.
- A read-only workspace: reservations are refused (nothing can be sent without a durable reservation).
- Storage failure while reserving: the request is not sent (fail closed).
- Unknown price with no cost limit: the attempt is admitted; its cost is recorded as unknown and the session total
  is shown as a lower bound with an unknown-cost count.
- Text fields hold labels and codes only; prompts, responses, keys, account e-mail and paths are never stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The workspace MUST store provider budgets: one session budget per AI session and optional role
  budgets under it, each with limits for requests, input tokens, output tokens and cost (with a currency label).
- **FR-002**: Before a request is sent, the system MUST durably reserve the attempt's worst-case usage against its
  role budget (if any) and its session budget in a single atomic step, and MUST refuse (and not send) when any limit
  would be exceeded by committed charges plus open reservations plus the new reservation.
- **FR-003**: Admission MUST be serialized by the workspace's single write transaction so that concurrent callers,
  threads or store handles on the same workspace cannot together exceed a limit.
- **FR-004**: Each attempt MUST record its budget(s), role, provider profile ID, model label, reserved usage,
  state, reported usage (or that usage is unknown), estimated cost (or unknown), failure code and timestamps.
- **FR-005**: Attempt states MUST be: reserved, dispatched, completed, failed_unsent, failed_sent, uncertain,
  cancelled. Only reserved/dispatched attempts can be settled; settlement is final.
- **FR-006**: Charging rules: completed or failed_sent with reported usage charge the reported usage; without
  reported usage they, and uncertain attempts, charge the full reservation; failed_unsent and cancelled-before-
  dispatch release the reservation.
- **FR-007**: On reopen, recovery MUST mark every reserved or dispatched attempt uncertain (charged at reservation)
  and MUST NOT send anything.
- **FR-008**: Totals per session and per role MUST be computable from the stored rows alone after restart.
- **FR-009**: The schema change MUST be a new numbered migration that leaves the pinned 0001 migration untouched,
  with its own pinned hash, and an existing version-1 workspace MUST upgrade in place.
- **FR-010**: The unified provider factory MUST be able to place a persistent-budget layer in every chain so that
  every outbound attempt reserves before it is sent; the existing MG-176 in-memory budget behaviour is unchanged.
- **FR-011**: A retry MUST be a new attempt with its own reservation.
- **FR-012**: Stored text MUST be bounded and MUST NOT contain prompts, responses, credentials, account e-mail
  addresses or personal paths.

### Key Entities

- **Provider budget**: id, kind (session or role), parent session budget (roles), session label, role, limits per
  dimension, currency label, created time.
- **Provider attempt**: id, session budget, role budget (optional), role, provider profile ID, model label, reserved
  requests/tokens/cost, state, usage known flag, reported tokens, cost (known or unknown), failure code, overrun
  flag, timestamps.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With 8 threads racing 4x the allowed number of reservations, admitted attempts equal the limit
  exactly and stored totals never exceed any configured limit (0 overspend in 100% of runs of the test).
- **SC-002**: After close and reopen, 100% of attempts, states and totals match the values before closing.
- **SC-003**: 100% of attempts open at shutdown are uncertain after recovery and stay charged at their reservation.
- **SC-004**: Zero requests reach the adapter when the reservation is refused or cannot be stored.

## Assumptions

- "Session" is an AI working session label chosen by the host (a composer session or studio run); it is a label,
  not a foreign key into the orchestration sessions table, because studio entry points have no orchestration task
  yet (MG-357..360 add task lifecycle later and may link attempts to tasks).
- Costs are stored as integer micro-units of the user-entered price currency; prices come from the user (MG-176).
- Worst-case input tokens use the MG-176 upper-bound estimate; output uses the request's maximum output tokens.
- The persistent ledger is per workspace; the in-memory MG-176 ledger stays as the per-chain view.
- No real provider is called in tests: mock adapters only.
- Exactly-once remote delivery cannot be guaranteed; uncertainty is reported, never hidden.
