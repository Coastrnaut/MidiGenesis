# Feature Specification: MG-494 Resume/retry routing

**Feature Branch**: `worktree-agent-a43a21fbeef2d4aa8` (spec directory `494-mg-494-resume-retry-routing`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-494 Resume/retry routing: Handle unknown outcomes, provider switch and budget renewal
explicitly; including interrupted tool loops. Acceptance: No duplicate paid calls after crash; model nondeterminism
acknowledged; an interrupted tool loop resumes from the last durable tool result without repeating paid calls. Lead
additions: (a) the provider factory's workspace-budget path uses the journal-ledger link so a factory-dispatched request
is charged exactly once across both views; (b) when the MG-372 retry policy is in use, factory chains are configured
without the MG-177 automatic retry so retries are never doubled."

**Design basis**: autocreator.md section 6 ("request intent/attempt kept, conservative reservation for uncertain
outcomes; explicit retry authorization, no hidden duplicate charges"; "On project reopen, show pending tasks, provider
configuration issues and user Resume action; do not send automatically"; "User can pause/cancel and continue offline or
switch provider for unfinished tasks"; owner amendment 2026-12-01: tool calls share the task's consent, budget, privacy,
audit, grant and lock checks; tool-produced changes are staged proposals only). Builds on MG-340/341 request journal,
MG-372 retry policy, MG-485 provider budget ledger (and its journal link, migration 0006), MG-482 provider factory,
MG-493 pauses, MG-174 strict tool loop and MG-361 role tools.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker. A real Claude/Qwen crash-resume check is not part of this feature (mocks only; real smoke belongs to MG-496 and
stays owner-pending).

- Q: Where are the turns of an interrupted tool loop kept so they can be resumed? → A: In the workspace, as ordered
  loop records (one per event: started, turn dispatched, turn answered, tool started, tool result, turn resolved,
  finished) on the task, with turn and tool-result content as local content blobs; one write transaction per record.
- Q: What does resume do with a model turn whose dispatch was recorded but whose answer was not? → A: Treats it as
  unknown: nothing is sent; only a person's retry with the duplicate-charge acknowledgement (billable) or abandon
  resolves it; abandon finishes the loop as failed; the earlier attempt stays charged in the ledger.
- Q: How does a request get charged exactly once when it goes through the factory with a workspace budget? → A: The
  caller reserves the ledger attempt first, links it in the journal intent (no own journal reservation), and hands
  that reservation to the chain for exactly its next send; the chain adopts it instead of reserving again. The retry
  policy's caller loop does this for every attempt when given a ledger binding.
- Q: How is "the durable retry policy owns retries" expressed for a chain? → A: A chain option naming the retry owner;
  for the durable owner the in-memory budget gets zero automatic retries and a no-retry policy, a build asking for
  in-pipeline retries is refused (factory.retry_owner), and the chain record says which owner applies.
- Q: What is a budget renewal? → A: A new session budget period under a new label with explicit limits, created by a
  person and recorded with an event naming the old and new labels; old spending stays in the old period.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After a crash nothing is paid for twice (Priority: P1)

The application stops (crash, power loss, killed process) while AI requests are in flight or after answers arrived.
On reopen MidiGenesis lists every unfinished request with what is known about it: never sent, sent with unknown outcome,
answer only partly received, or answered and saved. Nothing is sent automatically. An answer that was saved is reused,
never requested again. A request whose outcome is unknown is re-sent only when the musician explicitly chooses to retry
and acknowledges that the provider may already have charged for it.

**Why this priority**: The acceptance criterion "no duplicate paid calls after crash" is the core of the feature.

**Independent Test**: With a counting mock provider, run requests, simulate a crash at each recorded point (before
sending, after the dispatch mark, after the answer, after the save), reopen, and resume. The number of provider calls
after resume equals only the calls the musician explicitly authorized.

**Acceptance Scenarios**:

1. **Given** a request that was answered and saved before the crash, **When** the project is resumed, **Then** no
   provider call is made for it.
2. **Given** a request marked as dispatched without a saved answer, **When** the project is reopened, **Then** it is
   shown as "outcome unknown, may have been charged", stays charged at its reservation, and no call is made until the
   musician chooses.
3. **Given** that unknown request, **When** the musician chooses retry without acknowledging the possible duplicate
   charge, **Then** the retry is refused and nothing is sent.
4. **Given** a request that was recorded but never sent, **When** the musician chooses send, **Then** exactly one
   call is made and no acknowledgement is required.

---

### User Story 2 - An interrupted tool loop continues where it stopped (Priority: P1)

A role works with a curated set of musical tools (read, analyze, propose). Each model turn and each tool result is
saved as it happens. If the loop is interrupted, resuming rebuilds the conversation from what was saved: answered
model turns are not requested again, tool results already saved are reused, and the loop continues with the next turn.
A model turn whose outcome is unknown is sent again only with the musician's explicit, acknowledged choice, and the
result says that the new answer may differ from the lost one.

**Why this priority**: The amended acceptance criterion for MG-494; tool loops make several paid calls per task.

**Independent Test**: Run a scripted three-turn tool loop against a counting mock, interrupt it after each turn and
after each tool result, resume, and compare provider calls and the final transcript with an uninterrupted run.

**Acceptance Scenarios**:

1. **Given** a loop interrupted after turn 2's tool results were saved, **When** it is resumed, **Then** the provider
   is called only for turn 3 and the final transcript equals the uninterrupted one.
2. **Given** a loop interrupted after a model turn was saved but before its tool ran, **When** resumed, **Then** the
   tool runs once and no model turn is requested again.
3. **Given** a tool that changes state (propose) was started but its result was not saved, **When** resumed, **Then**
   it is not run a second time; the model receives an error result stating the tool's result was lost.
4. **Given** a model turn that was dispatched but not saved, **When** resumed without the musician's decision, **Then**
   nothing is sent and the loop reports that a decision is needed.
5. **Given** the musician retries that turn with acknowledgement, **When** resumed, **Then** exactly one call is made
   and the result is marked as possibly different from the lost answer (model nondeterminism).
6. **Given** a loop that already finished, **When** resumed, **Then** the saved result is returned with zero calls.

---

### User Story 3 - Switching provider or renewing a budget is my decision (Priority: P2)

For unfinished work the musician may switch to another configured provider (with that provider's consent confirmed)
or renew an exhausted budget by opening a new budget period with explicit limits. Neither happens automatically; each
choice is recorded with who made it. A switch never reuses the old provider's unknown request silently: the unknown
request stays charged and visible.

**Why this priority**: Required by "handle provider switch and budget renewal explicitly"; less frequent than resume.

**Independent Test**: Attempt each choice as an agent and as the musician, with and without consent confirmation,
with the same and a different profile; check records and that nothing was sent.

**Acceptance Scenarios**:

1. **Given** an unfinished task, **When** an agent (not a person) requests a provider switch or budget renewal,
   **Then** it is refused and nothing is recorded.
2. **Given** a switch to the same provider profile, or without confirmed consent, **When** requested, **Then** it is
   refused.
3. **Given** a valid switch, **When** recorded, **Then** the task's next request uses the new profile, the earlier
   unknown attempt keeps its charge, and nothing was sent.
4. **Given** an exhausted budget, **When** the musician renews it with new limits, **Then** a new budget period with
   those limits exists, earlier spending remains visible, and the renewal is recorded; nothing was sent.
5. **Given** no renewal, **When** a request would exceed the budget, **Then** it is refused before sending.

---

### User Story 4 - One charge per request across both views (Priority: P1)

A request sent through the shared provider pipeline with a workspace budget is visible in the request journal and in
the provider budget ledger. Both views report the same single charge, and the pipeline never retries on its own when
the durable retry policy is in charge, so a retry is always a new, visible, separately recorded attempt.

**Why this priority**: Closes two known gaps that would otherwise double-count money or double retries.

**Independent Test**: Send through a factory chain with a workspace budget and the journal link; check the journal
total, the ledger total and the single accounted total; make the mock fail with a retryable error and count calls.

**Acceptance Scenarios**:

1. **Given** a factory chain with a workspace budget, **When** a journal request is sent through it, **Then** exactly
   one ledger attempt exists for it, the journal entry links it, and the accounted total equals the ledger charge.
2. **Given** the durable retry policy is used, **When** the provider answers with a transient error, **Then** the
   chain makes exactly one call per attempt; every retry is a new journal attempt.
3. **Given** a chain configured for the durable retry policy but with in-pipeline automatic retries requested,
   **When** it is built, **Then** the build is refused.

### Edge Cases

- Journal intent refused after the ledger reservation: the reservation is released at no charge. Crash between the
  two: the open reservation is recovered as uncertain and stays charged (the conservative ledger rule: never
  under-charged); it is visible in the overview.
- A pre-reserved ledger attempt handed to a chain that is not in the reserved state: refused, nothing sent.
- A saved model turn whose stored content is corrupt: resume stops with an integrity error; nothing is sent.
- A resumed loop whose tool set or initial request changed: refused (digest mismatch); the musician starts a new loop.
- The loop's turn limit counts saved turns too: resuming never extends the bound.
- Main branch moved while the loop was interrupted: propose tools keep refusing as before (MG-361 rule).
- Read-only workspace (second instance): resume refuses to record or send anything.
- Unknown cost stays unknown; a renewed budget does not erase it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST produce, on demand and without sending or writing, a resume overview listing every
  unresolved request (never sent, unknown, response incomplete), every pending provider pause, and every interrupted
  tool loop with its state and the choices offered.
- **FR-002**: The system MUST never send a request automatically on reopen or resume; only an explicit choice of a
  person starts any call.
- **FR-003**: A request or model turn with unknown outcome MUST be re-sent only after a person's retry choice with an
  acknowledgement that a duplicate charge may occur (billable providers); the earlier attempt stays charged.
- **FR-004**: Answered and saved model turns and saved tool results MUST be reused on resume and never requested or
  run again.
- **FR-005**: Each model turn of a durable tool loop MUST be recorded before sending (write-ahead) and its answer
  recorded before any tool of that turn runs; each tool start and tool result MUST be recorded.
- **FR-006**: A started tool without a saved result MUST be re-run on resume only when the tool is declared safe to
  repeat (read or analyze class); otherwise the model receives an error result stating the result was lost.
- **FR-007**: A loop's bounds (turns, tool calls per turn, invalid inputs) MUST include saved turns; resume never
  extends them; a changed initial request or tool set MUST be refused.
- **FR-008**: A re-sent unknown turn or request MUST be marked as a new answer that may differ from the lost one
  (model nondeterminism), in the result and in the record.
- **FR-009**: Provider switch for an unfinished task MUST be person-only, require a different, valid provider profile
  and a confirmation that consent for that provider was checked, and MUST be recorded; nothing is sent.
- **FR-010**: Budget renewal MUST be person-only, MUST create a new budget period with explicit limits while keeping
  earlier spending visible, and MUST be recorded; nothing is sent.
- **FR-011**: The provider pipeline MUST accept a ledger reservation made beforehand for one send, so that the
  journal intent can link that reservation and the request is charged exactly once in both views.
- **FR-012**: A pipeline configured for the durable retry policy MUST make no automatic in-pipeline retries; a build
  that asks for both MUST be refused; the pipeline's description MUST say that retries are owned by the durable policy.
- **FR-013**: All records MUST hold codes, ids, digests and fixed text; model turns and tool results needed for resume
  are stored as local workspace content, never logged, never sent anywhere else.
- **FR-014**: Existing behaviour (MG-340/341 decisions, MG-372 retry chains, MG-485 accounting, MG-493 pauses, MG-174
  loop semantics without durability) MUST be unchanged.

### Key Entities

- **Resume overview**: read-only list of unresolved requests, pauses and interrupted loops with choices.
- **Durable tool loop record**: per task and loop id, the ordered records of started loop, turn dispatched, turn
  answered (content reference, usage, ledger attempt), tool started, tool result (content reference, error flag),
  turn resolution (person, choice, acknowledgement) and loop finished.
- **Provider switch record**: task, old and new profile, person, consent confirmation.
- **Budget renewal record**: old and new budget period labels, new limits, person.
- **Linked reservation**: a ledger attempt reserved before the journal intent and adopted by the pipeline for one send.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Across all simulated crash points of the test matrix, provider calls after resume equal the number of
  explicitly authorized calls (0 unless authorized) - 100% of cases.
- **SC-002**: An interrupted three-turn tool loop resumed at every interruption point produces the same final
  transcript as an uninterrupted run with only the missing turns requested.
- **SC-003**: For every factory-dispatched linked request, journal view total = ledger total = accounted total.
- **SC-004**: With the durable retry policy and a transient failure, in-pipeline calls per attempt = 1.
- **SC-005**: 100% of switch and renewal attempts by non-persons, or without consent confirmation, are refused.

## Assumptions

- Budget renewal is a new budget period (a new session budget label) rather than an edit of the old limits: the
  ledger keeps limits immutable and the old period's spending remains auditable.
- Tool safety for re-run is derived from the MG-361 tool class: read and analyze are safe, propose is not.
- Model turns and tool results of a durable loop are stored in the local workspace (needed to resume without paying
  twice); this is local data under the musician's control, like candidates.
- No real provider is called by this feature's tests; mocks are labelled as mocks.

## Non-goals

- Automatic retries, automatic provider fallback, account switching, or automatic budget renewal.
- Guaranteeing identical model answers on re-send (impossible; acknowledged instead).
- Graphical resume dialogs (host integration later; the overview is the data the UI shows).
