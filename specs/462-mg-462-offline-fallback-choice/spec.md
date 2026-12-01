# Feature Specification: MG-462 Offline fallback choice

**Feature Branch**: `worktree-agent-a417727c7a80cfd3a` (spec directory `462-mg-462-offline-fallback-choice`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-462 Offline fallback choice: Offer offline continuation after provider failure, explicit
label and decision. Acceptance: No silent cloud fallback; preserves previous candidate results."

**Design basis**: autocreator.md section 6 ("A declined network request never silently chooses another remote provider.
User can pause/cancel and continue offline or switch provider for unfinished tasks"; "No silent remote fallback"; "Offline
works even when no models configured"); CLAUDE.md Round 3 rules ("no silent fallback"; "Do not auto-resend uncertain
requests"). Builds on MG-493 provider pauses (choice `continue_offline`), MG-494 resume overview and provider switch,
MG-360 task assignment and MG-363 candidate storage.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker. Mocks only; no real provider is contacted.

- Q: Does choosing offline also restart the task? → A: No. It changes the task's provider assignment (and resolves
  matching pauses) only; the task runs offline the next time the person runs or resumes the session, through the existing
  flow. No generation starts and nothing is sent by the choice itself.
- Q: Which pending pauses does a task's offline choice resolve? → A: Every pending pause whose ledger attempt has the same
  role and provider profile as the task's current assignment; a pause matched to no unfinished task is its own offer and
  its choice resolves only that pause.
- Q: What happens to an uncertain task (a request may already have been sent)? → A: It is offered but blocked, with the
  reason that the uncertain request must be decided (retry or abandon) first; the choice is refused until then.
- Q: What is persisted? → A: Nothing new: the existing MG-360 assignment event (actor user, reason "resume: continue
  offline") and the MG-493 pause resolution event (`continue_offline`). Offers are derived on every listing.
- Q: Where does the person see it? → A: In a composer panel ("Offline fallback") listing offers as text rows with a
  "Continue offline" button acting on the selected row and a "Not now" button that only clears the selection; the outcome
  is shown in a text status line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Continue a failed task offline by an explicit choice (Priority: P1)

A role task assigned to a cloud or local model provider fails: the provider paused the work (rate limit, spend limit,
overload), the request failed, or the task was interrupted. The composer shows, next to that task, an offer labelled
plainly as offline continuation with native algorithms, saying that no request will be sent, that the previous
candidates of the task stay as they are, and what happened at the provider. Only when the musician chooses it does the
task move to the offline provider. Nothing changes while the offer is merely shown.

**Why this priority**: This is the feature: offline continuation after a provider failure, explicit label and decision.

**Independent Test**: Seed a workspace with a failed remote task and a pending pause; list offers (nothing written);
choose offline; the task's assignment is offline, the pause is resolved as continue offline, every earlier candidate is
byte-identical and no provider was called.

**Acceptance Scenarios**:

1. **Given** a remote task that failed, **When** the offers are listed, **Then** one offer for that task appears with the
   offline label, the failure reason and the statement that no request is sent, and the workspace is unchanged.
2. **Given** that offer, **When** the musician chooses offline, **Then** the task's provider becomes offline in one
   recorded reassignment by the user and any pending pause of the same role and provider is resolved as continue offline.
3. **Given** candidates already stored for the task, **When** the offline choice is made, **Then** every stored candidate,
   proposal and decision is unchanged.

---

### User Story 2 - No silent cloud fallback (Priority: P1)

Whatever fails, MidiGenesis never moves work to another remote provider on its own and never resends. The offline offer
is the only fallback offered by this feature, its target is always the offline provider, and an agent or the system
cannot accept it on the person's behalf.

**Why this priority**: The acceptance criterion "no silent cloud fallback".

**Independent Test**: Attempt the choice as an agent and as the system (refused, nothing written); verify the offer
model has no remote target and that listing offers or declining leaves the provider call count and the workspace
unchanged.

**Acceptance Scenarios**:

1. **Given** an offer, **When** an agent or the system tries to accept it, **Then** it is refused and nothing changes.
2. **Given** any offer, **Then** its target is the offline provider; no offer ever names a remote provider.
3. **Given** the musician dismisses the offer, **Then** nothing is written and the task keeps its provider.

---

### User Story 3 - Uncertain requests are decided first (Priority: P2)

When the failed task still has a request (or tool-loop turn) whose outcome is unknown - it may already have been charged
- the offer says so and choosing offline is refused until the musician has decided that request (retry or abandon)
through the existing resume overview. The uncertain request is never resent automatically.

**Why this priority**: Prevents hidden duplicate charges and keeps one authority for unknown outcomes.

**Independent Test**: Seed a dispatched-then-crashed request on the task; the offer is marked blocked with the reason;
choosing offline is refused; after abandoning, the choice succeeds; the request was never resent.

**Acceptance Scenarios**:

1. **Given** a task with an unknown-outcome request, **When** offers are listed, **Then** its offer is blocked with an
   explanation pointing to the decision needed.
2. **Given** that blocked offer, **When** the musician chooses offline, **Then** it is refused with a specific reason and
   nothing changes.

---

### User Story 4 - The offer in the composer, by keyboard (Priority: P2)

The composer's panel lists the offers in text (task, role, provider, what happened, consequence) with a "Continue offline"
button per selected offer and a "Not now" option; the result is announced as text. Everything is reachable by keyboard
and has accessible names; status is never conveyed by colour alone.

**Independent Test**: Offscreen widget test over a real store: the list shows the offer, the button acts only on the
selected offer, the status line states the outcome, controls have accessible names and are in the tab order.

### Edge Cases

- A task already offline is never offered (nothing to fall back from).
- A finished task (succeeded, waiting approval, approved, cancelled) is not offered.
- A pause whose role or provider matches no unfinished task still appears as an offer without a task; choosing offline
  resolves the pause only.
- A pause already resolved by another path is not resolved twice; the task reassignment still proceeds.
- A read-only workspace: offers are listed, choosing is refused with the store's read-only error.
- An offline choice on a task whose role may only run offline is unaffected (already offline, never offered).
- Concurrent change (assignment version moved since listing): refused as stale by the assignment authority.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST list offline-fallback offers read-only: for each unfinished task (queued, ready, failed,
  interrupted, uncertain) whose provider is not offline and that has a provider failure signal (task failed, interrupted
  or uncertain, or a pending provider pause of the same role and provider), and for each pending pause not matched to a
  task.
- **FR-002**: Each offer MUST carry a fixed plain-language label naming offline continuation with native algorithms, the
  failure reason, the current provider profile id, a statement that no request is sent, that previous candidates are kept,
  and whether the offer is blocked and why.
- **FR-003**: Listing offers MUST NOT write to the workspace, call a provider or change any budget.
- **FR-004**: Choosing offline MUST be the person's decision only; agents and the system are refused.
- **FR-005**: Choosing offline MUST reassign the task to the offline provider through the existing assignment history
  (one user-attributed version, reason naming the offline continuation) and resolve each pending pause of the same role and
  provider as continue offline; it MUST NOT name, pick or switch to any remote provider.
- **FR-006**: Choosing offline MUST be refused while the task has a request or tool-loop turn with an unknown outcome; the
  refusal names that the request must be decided first. Nothing is resent.
- **FR-007**: Choosing offline MUST NOT modify, delete or supersede any stored candidate, proposal or decision.
- **FR-008**: Dismissing an offer MUST write nothing.
- **FR-010**: Tasks of completed or cancelled sessions MUST NOT be offered.
- **FR-011**: If the reassignment succeeds and a pause resolution then fails, the error MUST be reported and the pause
  MUST remain reachable as its own offer; nothing is rolled back silently.
- **FR-012**: Offers, refusals and the records written MUST contain ids, codes and fixed text only (no prompt text,
  provider response, key, account e-mail or path).
- **FR-009**: The composer MUST present the offers and the choice in a panel with text status, accessible names and
  keyboard operation.

### Key Entities

- **Offline fallback offer**: task (optional), role, current provider profile, failure source (task state or pause
  reason), label, consequence text, blocked flag and reason, pause attempt ids it would resolve. Derived, never stored.
- **Offline choice outcome**: the new assignment version (when a task), the pauses resolved.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test matrix, 100% of offers target the offline provider; 0 offers name a remote provider.
- **SC-002**: Listing offers and dismissing them change 0 workspace events and 0 provider calls.
- **SC-003**: After an offline choice, 100% of the task's stored candidates are byte-identical to before.
- **SC-004**: 100% of choice attempts by an agent or the system, and by the person while an unknown-outcome request is
  open, are refused with nothing written.
- **SC-005**: The fallback is reached from the composer with 1 selection and 1 activation, by keyboard alone.

## Assumptions

- "Offline" means the built-in native-algorithm provider profile `offline`; running the offline work afterwards is the
  existing session flow (the task's next run uses its current assignment); this feature does not start generation.
- Switching to another remote provider remains MG-494/MG-461 (fresh consent); this feature offers offline only.
- Offers are recomputed from the workspace each time; nothing new is persisted besides the existing assignment and pause
  resolution records.
- Mocks only; no real provider is contacted by tests.

## Non-goals

- Automatic fallback of any kind; changing the failover policy (MG-493); retrying requests; budget changes.
