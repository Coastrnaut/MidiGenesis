# Feature Specification: 'Vary with AI' keeps every answer that was already paid for

**Feature Branch**: `fix/recheck-studio-1` (spec folder `specs/4048-mg-4048-vary-keeps-paid-answers`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4048 (found by the re-check of MG-560, report G1). "Vary with AI" (and the other contextual AI actions)
asks the connected model for 1 to 8 alternatives one request after another (the count box, 3 by default). The answers
are held in memory until the last one is back. When a later request fails, is cut off or does not answer with one
result object, every earlier good answer is dropped, the action's record says no request was made, and trying again
pays again. A stop of the program during a later request loses them the same way.

## Clarifications

### Session 2026-12-22

- Q: After an answer that arrived but was cut off or was not one result object, are the remaining requests of that action still sent? → A: No; the action stops there (a provider or length problem would likely repeat at a cost). An answer that is one result object but is refused by the role-result checks does not stop it.
- Q: When some candidates were stored and a later request failed, how is the outcome recorded? → A: The outcome stays "stored" and the ending failure goes in a new field `failure` of the record; older readers are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Answers already paid for wait in Approvals (Priority: P1)

A person selects a section, chooses "Vary with AI", keeps the count at 3 and creates the alternatives with the connected
model. The first two answers arrive; the third request fails (the provider is overloaded). The person finds the two
alternatives waiting in Approvals, and the action's record and status say that three requests were made and which
failure ended the third.

**Why this priority**: each answer may have been charged. Dropping it loses paid work and makes the person pay again.

**Independent Test**: through the studio window (offscreen, a MOCK provider behind the studio's real connection chain):
answers good, good, overloaded. Two candidates wait in Approvals, the record says three requests and names the failure.

**Acceptance Scenarios**:

1. **Given** a connected model and a song with notes, **When** the person runs "Vary with AI" with count 3 and the
   answers are good, good and an overload failure, **Then** two candidates wait in Approvals, the action record says
   requests 3 and names the failure code, and the dialog's status says that 2 of 3 alternatives were stored and why the
   last one failed.
2. **Given** the same, **When** the second answer is not one result object, **Then** the first is stored, no third
   request is sent, and the record says requests 2 and names `ctx.reply_malformed`.
3. **Given** all three answers are good, **When** the action ends, **Then** three candidates wait, the record says
   requests 3 and no failure, exactly as before this feature.

---

### User Story 2 - A stop during a later request keeps the stored answers (Priority: P2)

The program stops (crash, power loss, closed by the system) while the third request is under way. On reopening, the two
answers already received wait in Approvals, and nothing is sent again by itself.

**Why this priority**: the same paid work is lost by a stop as by a failure.

**Independent Test**: while the third request is in flight, the song already holds the two candidates (read from the
store by a second reader); reopening the song shows them and sends nothing.

**Acceptance Scenarios**:

1. **Given** two answers received, **When** the third request is in flight, **Then** both candidates are already stored
   in the song before that request is sent.
2. **Given** the program stopped during the third request, **When** the song is reopened, **Then** the two candidates are
   listed and the provider receives no request.

---

### User Story 3 - A failed store stops the sending (Priority: P3)

When an answer cannot be stored (the song cannot be written), no further request is sent for that action, and the
failure is named.

**Why this priority**: sending more requests whose answers cannot be kept would spend money for nothing.

**Independent Test**: the store refuses the first candidate write; the provider has received exactly one request and the
action reports the store failure.

**Acceptance Scenarios**:

1. **Given** count 3 and a store that refuses the candidate write, **When** the first answer arrives, **Then** no second
   request is sent and the action ends with the store's error.

### Edge Cases

- Count 1: behaviour unchanged (one request; a failure stores nothing and says so).
- The first request fails at the provider: nothing stored, the record says requests 1 (not 0) and names the failure. If it is
  refused on this computer before sending, the record says requests 0.
- An answer that arrives but is refused by the role-result checks (out of scope, locked notes) is not a candidate, as
  today; later requests still go out, since that answer was read and judged, not lost.
- Two answers with the same patch: stored once, as today (the candidate store's own de-duplication).
- Hosts that answer all alternatives at once without the per-answer step keep working as before (all answers are
  judged after the reply).
- Other places that send several paid requests for one action are listed with file and line (FR-007); each keeps its
  answers or gets its own id.
- A later answer cannot be stored: the earlier ones stay in the song and are listed as recovered after reopening.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each good answer of a contextual AI action MUST be stored as a candidate (or judged and refused) before the
  next request of that action is sent.
- **FR-002**: When a later request fails (the provider's code), is cut off at the output limit (`ctx.reply_cut_off`) or is
  not one result object (`ctx.reply_malformed`), the answers already stored MUST stay stored and wait in Approvals; no
  further request of that action is sent. A received answer that is cut off, malformed or refused by the safety checks
  (`response.*`) is kept under Refused AI answers with its code and the model that served it, never its words (MG-4131).
- **FR-003**: The action's record MUST state the number of requests that left this computer (a request
  that failed at the provider counts; one refused on this computer by the budget, consent or policy check does not) and the failure
  code of the request that ended the action. When at least one candidate was stored, the outcome is "stored" and the
  failure code is kept in the record's new field `failure`; when none was stored, the outcome is "failed" with that code,
  as today.
- **FR-004**: The studio's dialog status MUST say how many alternatives were stored out of how many were asked, and name
  the failure, whenever an action ended early, except when storing fails (FR-005): then it names only the store's error,
  and the answers stored before are listed after the song is reopened (MG-4400). When none was stored, the status says
  that no candidate was stored and names the failure's code, not the number asked.
- **FR-005**: When storing an answer fails, no further request of that action MUST be sent, and the action ends with the
  store's error.
- **FR-006**: Nothing is sent again by itself: no retry of the failed request, and no request on reopening.
- **FR-007**: Every other product place that sends several paid requests for one person's action MUST be listed in the
  plan's research with file and line, and each either keeps its answers already or gets its own new id.
- **FR-008**: A test MUST go the person's way: the studio window offscreen, "Vary with AI" in the dialog with count 3, a
  MOCK provider behind the studio's real connection chain answering good, good, overloaded. It MUST fail when the
  answers are held until the end again (planted: return at the first failure without storing).
- **FR-009**: On the AI-verb route (Claude API), a reply cut off at the output limit MUST NOT be used
  (`route.api.reply_cut_off`). It, and a reply refused after it arrived, MUST be booked as charged when its cost is known,
  and nothing is sent again.

### Key Entities

- **Context action record** (`context.result` event): outcome, candidates, code, requests, tokens; gains the failure
  code of an early end when candidates were stored.
- **Candidate**: one stored alternative, waiting in Approvals.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With answers good, good, failure, 2 of 2 good answers are kept (today 0).
- **SC-002**: The record's request count equals the number of requests the provider received, in every tested case.
- **SC-003**: After a stop during a later request, 100% of the answers received before it are listed on reopening, and
  the provider receives 0 requests at reopening.
- **SC-004**: With a store failure on the first answer, the provider receives exactly 1 request.
- **SC-005**: For one cut-off and one refused reply on the AI-verb route: 1 request, song unchanged, booking charged with a
  cost above 0.

## Assumptions

- The provider path, consent, budget and audit layers stay as they are; only the order "send, store, send" changes.
- New-songs-only: the extra failure field is new; older records without it read as before.
- No metric registry rows, no provider call or spend outside MOCK tests.
- A stop of the program is shown by the durable state before the next send (the candidates are in the store while the
  next request is in flight); the test does not kill a process.
