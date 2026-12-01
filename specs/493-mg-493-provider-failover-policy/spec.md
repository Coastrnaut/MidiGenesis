# Feature Specification: MG-493 Provider failover policy

**Feature Branch**: `worktree-agent-afb2dbbf6867cc385` (spec directory `493-mg-493-provider-failover-policy`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-493 Provider failover policy: honor existing authentication handling (key-file account failover only on 401/403); rate-limit/spend/529 overload pause with a manual, user-authorized choice and budget accounting; no switching accounts to evade limits; no automatic remote fallback. Pauses persist in the workspace and are never resolved automatically on reopen."

**Design basis**: autocreator.md section 6 ("No silent remote fallback, background network, or account switching to
evade usage limits; preserve existing authentication-error behavior only within approved policy and recheck consent";
"explicit retry authorization, no hidden duplicate charges"; "A declined network request never silently chooses
another remote provider. User can pause/cancel and continue offline or switch provider for unfinished tasks").
Builds on the key-file account failover (MG-169 amendment), MG-176/MG-177 retries, MG-482 factory, MG-485 ledger.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Is "wait and retry" offered for a spend limit? → A: Yes, with the explanation that it only helps after the limit
  is raised or resets (the provider says retries fail until then); the musician decides.
- Q: Where does the policy layer sit in the chain? → A: Directly outside the workspace budget layer (so the attempt id
  is known), inside the MG-176 budget, so the in-memory budget sees a non-retryable failure and never retries it.
- Q: What does "continue offline" or "cancel" store? → A: Only the resolution; no attempt, no request. The host then
  runs native algorithms or stops the task.
- Q: How is consent for a switched provider proven? → A: The host passes a confirmation that its MG-486 consent check
  succeeded for the target profile; without it the resolution is refused. The resolution records the target profile id.
- Q: Is a pause recorded when the chain has no workspace budget (no attempt id)? → A: The result is still marked not
  retryable and the decision is reported to the host; storing needs an attempt id, so the pause store is used only
  with a budget binding.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Limits pause the work and wait for me (Priority: P1)

While an AI role is working, the provider answers "rate limited", "spend limit reached" or "overloaded". MidiGenesis
does not retry on its own, does not switch to another account and does not fall back to another provider. The work
pauses, the pause is recorded in the project, and the musician sees why and the choices: wait and retry with the same
provider, continue offline, switch this unfinished work to another provider of their choosing (with fresh consent),
or cancel.

**Why this priority**: Prevents hidden charges, account-limit evasion and silent data sharing with another provider.

**Independent Test**: Run a request through the shared pipeline against a mock that answers 429 (and 529, and a
spend-limit error); exactly one request reaches the mock, no other provider or account is used, and one pause is
recorded with its reason and choices.

**Acceptance Scenarios**:

1. **Given** a 429, 529 or spend-limit answer, **When** it returns, **Then** exactly one request was sent, the result
   is marked not automatically retryable, and a pause with that reason is stored.
2. **Given** several key-file accounts, **When** the active account is rate limited, **Then** the account does not
   change.
3. **Given** a paused exchange, **When** the project is closed and reopened, **Then** the pause is still pending and
   nothing is sent until the musician chooses.

---

### User Story 2 - My choice is authorized and accounted (Priority: P1)

The musician resolves a pause. "Wait and retry" creates a new, separately reserved attempt in the budget ledger (so
the retry is visible and counted, and refused if the budget is exhausted). "Switch provider" is accepted only for a
different provider profile and only with confirmed consent for it. Only the musician can resolve a pause; an agent or
the system cannot.

**Acceptance Scenarios**:

1. **Given** a pause, **When** the musician chooses wait-and-retry, **Then** a new attempt is reserved against the
   same budgets and the pause is resolved; if the budget is exhausted the choice is refused and the pause stays.
2. **Given** a pause, **When** an agent or the system tries to resolve it, **Then** it is refused.
3. **Given** a pause, **When** switch-provider names the same profile or lacks consent, **Then** it is refused.
4. **Given** a resolved pause, **When** it is resolved again, **Then** it is refused.

---

### User Story 3 - Authentication handling stays as it was (Priority: P2)

When a key-file account's key is rejected (401/403), the existing behaviour continues: the next usable key-file account
is tried within the same provider, with a notice. No other error switches accounts, and the Credential Manager key never
switches.

**Acceptance Scenarios**:

1. **Given** key-file accounts and a 401 on the first, **When** the request is sent, **Then** the second account is
   used and a switch notice is emitted (existing behaviour).
2. **Given** a 403/401 without key-file accounts, **When** it returns, **Then** it fails without any switch or pause.

### Edge Cases

- Other failures (timeouts, server errors, malformed answers) are not pauses; they fail as before (MG-177 policy).
- A user-set spend limit answered as HTTP 400 is classified by the existing resilience mapping as a spend limit and
  pauses like the others.
- Pausing without a workspace (no pause store) still marks the result not retryable and reports the choices.
- Retry waits suggested by the provider are shown, never acted on automatically.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One decision rule MUST classify failures: authentication/permission -> existing key-file account
  failover (only with key-file accounts active), rate limited/spend limit/overloaded -> pause, anything else -> fail.
- **FR-002**: A pause MUST never retry automatically, switch accounts or use another provider; the failure returned to
  the caller is marked not retryable.
- **FR-003**: A pause MUST be stored in the workspace with the attempt, reason, failure code, status, suggested wait
  and offered choices, and MUST survive restart as pending.
- **FR-004**: Choices MUST be: wait and retry (same provider), continue offline, switch provider (different profile,
  consent confirmed), cancel. No account-switch choice exists.
- **FR-005**: Only a user may resolve a pause; each pause is resolved once; the resolution is stored.
- **FR-006**: Wait-and-retry MUST reserve a new attempt in the MG-485 ledger with the original attempt's role,
  profile and worst-case usage; refusal leaves the pause pending.
- **FR-007**: The unified provider factory MUST be able to add the policy layer; with it, automatic rate-limit
  retries are disabled for that chain.
- **FR-008**: Nothing in this feature sends a request on its own.

### Key Entities

- **Pause**: attempt, reason (rate_limited, spend_limit, overloaded), failure code, HTTP status, suggested wait,
  choices, time; resolution (choice, actor, new attempt or target profile, time).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 429, 529 and spend-limit answers, exactly 1 request reaches the provider and 0 reach any other
  provider or account.
- **SC-002**: 100% of pauses remain pending after reopen until a user resolves them.
- **SC-003**: 100% of wait-and-retry resolutions create exactly one new reserved attempt; 0 hidden retries.
- **SC-004**: 100% of resolution attempts by non-users, with the same profile, without consent, or repeated are
  refused.

## Assumptions

- Pauses are stored as workspace events (kinds `provider.paused`, `provider.pause_resolved`) with JSON payloads; no
  new schema migration (the next migration number belongs to the durability work).
- The studio UI for choosing is a later shell feature; this feature provides the decision, storage, authorization and
  accounting, tested with mock providers.
- Consent for a switched provider is confirmed by the host through the MG-486 consent gate before the resolution is
  recorded; the resolution only records that it was confirmed.
