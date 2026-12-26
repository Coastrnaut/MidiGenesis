# Feature Specification: The call-limit check and the rate-limit wait are used by the product (MG-4822)

**Feature Branch**: `feat/mg-4822-call-limit-verdict`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4822 "Product code calls MG-1363's verdict and hold (today only tests do). MG-1363 is not recorded before that."

## Background

MG-1363 built two safeguards: a check that a tool run made exactly the requests its call limit allows, counted a second time where requests reach the provider,
and a wait that keeps the next request back after a provider answered "too many requests". Only tests use them. So a hidden extra request in a role task would go
unnoticed, and a person who chooses Retry this step right after a rate limit sends a request that the provider will probably refuse again.

## Clarifications

### Session 2026-12-25

These are documented, reversible defaults of the builder, not answers of the owner.

- Q: Does a failed call-limit check make the command fail? → A: No. It is shown in the result and as a warning; the outcome and exit code stay as they are.
- Q: Is a very long wait sat out? → A: No. Above the connection's longest retry wait the request is refused at once and the seconds left are named.
- Q: What is offered after the person cancelled a running wait? → A: What is offered today after a cancelled request; the rest of the wait still applies.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A role task shows that it stayed within its call limit (Priority: P1)

A person or an agent runs one role task from the command line. The result names how many requests reached the provider, counted apart from the run itself, how
many the run counted, how many were reserved, and whether that fits the limit.

**Why this priority**: an unseen extra request spends money and makes two runs incomparable.

**Independent Test**: run role tasks with a stand-in provider: one that ends early, one that ends at the limit, one that is refused at the limit; read the result.

**Acceptance Scenarios**:

1. **Given** a task that ends before its limit, **When** it has run, **Then** the result names equal counts and says that the limit was kept.
2. **Given** a task that reaches its limit and answers in the final turn, **When** it has run, **Then** the counts equal the limit plus one, and the limit was kept.
3. **Given** a task whose final turn is not a usable answer, **When** it has run, **Then** the result says that the check failed, with the reason code, and a warning
   names it; the command's own error is the one of today.
4. **Given** a part of the program that repeats a request in secret, **When** a task runs, **Then** the check fails with the code of a hidden call, a warning names
   both counts, and the event log has a line for it.
5. **Given** a request that was refused on this computer before it left, **When** the task ends, **Then** no missing or hidden call is reported for it.

---

### User Story 2 - After a rate limit the next request waits as long as the provider asked (Priority: P1)

The provider answered "too many requests" and named a wait. The person chooses Retry this step. The request leaves when the named time has passed.

**Why this priority**: a request sent too early is refused again and can lengthen the block.

**Independent Test**: a local stand-in server that answers 429 with a wait of two seconds, then a good answer; retry at once; compare the arrival times.

**Acceptance Scenarios**:

1. **Given** a rate-limited request with a named wait, **When** the person retries at once, **Then** exactly one more request arrives, not earlier than the wait.
2. **Given** the same, **When** the person does nothing, **Then** no request is sent.
3. **Given** a wait that is running, **When** the person cancels, **Then** nothing is sent, the page says so and that it costs nothing; the request after that still
   waits for the rest.
4. **Given** a named wait longer than the longest retry wait, **When** the person retries, **Then** the request is refused at once with the seconds left,
   nothing is sent, and Retry this step stays offered; after the time has passed it is sent.
5. **Given** an answer without a named wait, **When** the person retries, **Then** the request leaves at once, as today.
6. **Given** a wait that is running, **When** the person looks at the page, **Then** it says for how many seconds it still waits, why, that the request has not been
   sent and that Cancel costs nothing now; when the request leaves, the page says that it asks.
8. **Given** a plan request that waits, **When** the program ends, also by force, **Then** the reopened song holds no record of that request, no text says that its
   outcome is unknown, and Retry this step is offered.
9. **Given** the same, **When** another song or branch is opened, **Then** nothing is sent or stored in either song, and the page says so.
7. **Given** the same in a composer session, or in the window of an AI action on a marked part, **When** a request is held back there, **Then** its status says the same.

### User path

```
PATH      midigenesis_ws studio role run (mock provider); studio (offscreen) > AI song > Retry this step
INPUT     (1) a role task with --max-turns 2 whose model keeps asking for tools (2) a plan request answered 429, retry-after 2, then Retry (3) the same with retry-after 600
SEES      (1) call_limit in the result; the warning when it fails (2) "Waiting 2 s before asking ... Nothing has been sent yet; Cancel step now costs nothing.",
          then "Step 2 of 5: asking ...", then the plan; after Cancel in the wait "Cancelled while waiting: ... was not sent and costs nothing." (3) "... was held back: ... N s are left ... nothing was sent. Retry this step ..."
STORED    (1) nothing new (2, 3) the attempts, as today
KILL      in the wait of a plan request: nothing of it is stored or booked, the restart offers Retry this step; in a composer session and in the AI verbs tab the request held back
          is already recorded, so the restart says that it may have been sent; nothing is sent at the next start
NOT       a factory run or a one-request command: today's behaviour
TEST      backlog.mg_4822.ac01 to ac12, gate tier, offscreen
```

### Edge Cases

- A dry run sends nothing and shows no check.
- A run without a budget session reserves nothing in the ledger; its limit plus one final turn counts as reserved.
- Generate > Compose builds a new connection for each song, so no wait applies there. A composer session builds one for each run, so a wait applies only within a run.
- The wait ends at the moment the person cancels: the cancel is looked at once more before the request leaves.
- The pause becomes known only after the request was recorded (another request on the same connection was rate limited while this one waited for its turn): the page
  shows the wait and a cancel in it sends nothing, but a program that ends in it leaves a request with an unknown outcome.
- Cancel after the request has left: today's text; its outcome is unknown and it may be charged.
- The connection is built anew (other limits, prices, song or network settings): the wait is forgotten, as is everything else of the old connection.
- A spend refusal is no rate limit and starts no wait.
- The wait would pass the session's time limit: refused at once, as MG-1363 has it.
- The computer's clock is set during a wait: the wait uses elapsed time.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio role run` MUST count the requests at the provider itself, below every other layer, with and without a budget session.
- **FR-002**: Its result MUST name that count, the run's own count, the reserved requests, the limit, whether the check passed, and the reason codes if not.
  It passes only when all of this holds: the requests at the provider equal the run's own count; they are not more than the reserved ones; the run's own count is not
  more than the limit, plus one when a final request was allowed; that final request, if made, brought an answer in words. So a run can keep its limit and still fail
  the check; the reason code says which part failed.
- **FR-003**: A failed check MUST add a warning and, when events were asked for, an event line. It MUST NOT change the outcome, the exit code, the proposals or the
  stored records, and MUST NOT send or resend anything.
- **FR-004**: A request refused on this computer before it left MUST NOT count as a missing or hidden call.
- **FR-005**: The studio's AI connections MUST keep the next request back until the wait that the provider named in a rate-limit answer has passed.
- **FR-006**: The wait MUST NOT send anything by itself, change the key, the provider or the model, or replace a consent or approval; it MUST end when the
  person cancels.
- **FR-007**: A remaining wait longer than the longest retry wait of the connection MUST be refused at once, with the seconds left and nothing sent.
- **FR-008**: Retry this step MUST stay offered after such a refusal, for the same request.
- **FR-010**: While a request is held back, the page that asked for it MUST show the seconds left, the reason, that the request has not been sent and that Cancel
  costs nothing now. It MUST NOT show the text of a running request, and MUST show that text again when the request leaves.
- **FR-011**: A cancel during the wait MUST send nothing, and the page MUST say that the request was not sent.
- **FR-014**: A role whose request was refused because of a long pause MUST NOT be recorded as one whose budget was used up.
- **FR-013**: The AI verbs tab MUST show the wait of its Claude API connection as FR-010 has it.
- **FR-012**: A plan request MUST be stored only when the pause known at the press has passed. Until then a cancel, another song or the end of the program MUST leave no
  record of it, and Retry this step MUST stay offered for a rate-limited request.
- **FR-009**: Routes that build a new connection for each request (the factory, one-request commands) keep today's behaviour.

### Key Entities

- **Call-limit check**: requests at the provider, requests the run counted, reserved requests, limit, kept or not, reason codes.
- **Rate-limit wait**: the time until which one connection keeps its next request back.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 4 of 4 role tasks (early end, end at the limit, refused at the limit, refused before sending) the shown count equals the requests the stand-in
  received, and the check's result is the expected one.
- **SC-002**: A planted secret repeat is reported in 1 of 1 runs.
- **SC-003**: After a rate limit with a named wait of 2 seconds, 0 requests arrive before the wait has passed and exactly 1 after the person's retry.
- **SC-005**: While the stand-in has received only the rate-limited request, 0 texts of the page say that the next one is asked after the wait has begun; each one shown
  during the wait names the seconds and that nothing has been sent.
- **SC-004**: With a named wait of 600 seconds, the request is refused without any waiting and 0 requests arrive.

## Assumptions

- Built on MG-1363 (feat/group-22-ai-routes); joins with it or after it.
- The longest retry wait is the connection's existing setting, 60 seconds by default.
- The wait applies to one connection. The AI song tab and the AI actions share one, the AI verbs tab has its own, and a composer session builds one for each run.
- `studio role run` takes only mock and replay providers today, so its check guards no paid request yet; it is ready for the day it does.
- The count is taken where the run hands a request to the provider. A repeat inside a provider's own program is not seen by it.
- The new wording is a default until the owner has read it. No consent or privacy text changes.
