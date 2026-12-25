# Feature Specification: the composer session and the AI song flow share one limit and one count (MG-4735)

**Feature Branch**: `feat/mg-4735-composer-spend-limits`

**Created**: 2026-12-25

**Status**: Draft

**Input**: "The composer session follows the same spending limits as the AI song flow, and both draw on one count per window and kind of
AI." Fault found by reading at a29f9a7077, not seen in a run: the AI song flow takes the stricter of the Provider studio's limits and the
limits on the parameters page ("Requests per session", "Token budget per session"). The composer session, a resumed run included, takes the
Provider studio's only, and has a count of its own.

**What the fault costs today**

| The person's setting | AI song flow | Composer session |
|---|---|---|
| Provider studio 0 (no limit), parameters page N | stops at N | the page's token limit is never looked at; its request limit is counted anew for each run |
| Provider studio N | stops at N | sends up to N more |

## Clarifications

### Session 2026-12-25 (documented defaults; nobody could be asked)

- Q: Do requests that were used before an interruption still count after "Resume interrupted run"? → A: Yes, in the same window: the count belongs
  to the window, not to the run (FR-004).
- Q: Do they still count after the program was closed and opened again? → A: No. A new window starts a new count, as for every other limit
  (MG-4354, lead, 2026-12-23: "the count stays per window"). A count that outlives the program would need a word and a reset for the
  person, and is a new feature. Reversible; reported to the lead.
- Q: What happens when the flow's request holds the rest of the limit while the composer session wants to send? → A: The composer's request
  is refused and nothing is sent; it does not wait. The message says that a request on its way is counted (FR-006).
- Q: What does a local model do? → A: The same rule with its own count. Its own default is "no limit", so nothing changes until the person
  sets a limit (FR-001, FR-002).
- Q: Do the AI verbs, Generate > Compose, the connection test and the status check join this count? → A: No. They get the parameters page's limits where
  they take the studio's spend safety (FR-008), but keep their own counts, as MG-4354 decided. Reported.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A resumed run gets what is left, not a new limit (Priority: P1)

A person allows N requests. The AI song flow used N-1 of them when the run was interrupted. They press "Resume interrupted run". One more
request leaves the computer. After that the session says that the request limit is reached.

**Why this priority**: these are paid requests. A limit that starts again when a run is resumed is no limit.

**Independent Test**: the studio window with a scripted stand-in for Claude that counts the requests that reach it: N-1 requests in the
flow, an interrupted run, the button, and the text of the session's log.

**Acceptance Scenarios**:

1. **Given** a request limit of N in the Provider studio, N-1 requests used in the flow and an interrupted run, **When** the person presses
   "Resume interrupted run", **Then** exactly 1 more request is sent, and the log names the request limit, N, and that nothing was sent
   for the refused request.
2. **Given** no limit in the Provider studio and N requests per session on the parameters page, **When** the same happens, **Then** the
   result is the same.
3. **Given** a cost limit that has room for one more request, **When** the person resumes the run, **Then** exactly 1 more request is sent
   and the log names the cost limit.
4. **Given** a token limit on the parameters page that has room for one more request, **When** the person resumes the run, **Then** exactly
   1 more request is sent and the log names the token limit.

---

### User Story 2 - An ordinary composer run follows the same limits (Priority: P1)

A person starts the composer session with Claude, without any interruption. It stops where the AI song flow would stop, and what the flow
used already counts.

**Why this priority**: this is the more frequent way, and it has the same hole.

**Independent Test**: as in story 1, with a new run instead of a resumed one, and in the other order.

**Acceptance Scenarios**:

1. **Given** N-1 of N requests used in the flow, **When** the person starts a composer run that would send more, **Then** exactly 1 more
   request is sent. This holds for a limit set in the Provider studio, for one on the parameters page and for a cost limit.
2. **Given** a composer run used all N requests, **When** the person asks the flow for a plan, **Then** nothing is sent and the flow's
   message names the limit.
3. **Given** both places hold a limit, **When** the run is made, **Then** the smaller one holds.

---

### User Story 3 - Both at the same time never pass the limit together (Priority: P1)

A person starts a composer run while the AI song flow is still waiting for an answer. Together they send no more than N requests and never
go past the cost limit.

**Why this priority**: two pieces of work that both look at the same rest before either has used it would each spend it.

**Independent Test**: many simultaneous sends from the flow's connection and the composer's connection with a limit of N; the stand-in
counts what reaches it.

**Acceptance Scenarios**:

1. **Given** a limit of N requests, **When** the flow and the composer session send at the same time, **Then** exactly N requests are sent
   in all.
2. **Given** a cost limit with room for one request, **When** the flow's request is still on its way, **Then** the composer session's
   request is refused, and the message says that a request on its way is counted.
3. **Given** that request ends and cost less than its highest possible price, **When** the composer session sends again, **Then** the unused
   part is available again.

### Edge Cases

- The program is closed and opened again: a new window starts a new count, as for every other limit of the studio. The interrupted run can
  be resumed there; the limit then counts from the opening of that window. The song's cost record still shows both periods.
- The person changes a limit, a price or the song between two requests: the count goes on.
- The person changes from Claude to a model on the local computer: that way has a count of its own, as before.
- A local model: the parameters page sets no request or token limit for it by itself. A limit that the person set there holds in the
  composer session too.
- The rest of the limit is held by a request on its way: the other request is refused, not queued.
- A run is cancelled while its request is on its way: the request counts.
- A request fails before it leaves the computer: it does not count, and what was held for it is free again.
- A request was sent and the answer reports no use: it counts at its highest possible price.
- An earlier request has no known price and a cost limit is set: the next one is refused in both places, as before in one.
- No limit is set anywhere: both send as before.
- An open answer to a request that was sent before the interruption: the person decides about it as before; nothing is sent again by itself.
- Claude Code (the subscription way) has its own usage guard and stays as it is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A composer run with a provider, new or resumed, MUST follow the stricter of the Provider studio's limits and the limits on the
  parameters page, for requests, tokens and cost, as the AI song flow does.
- **FR-002**: The AI song flow, with the AI actions that use its connection, and the composer session MUST be counted together, one count
  per window and way (Claude, local model).
- **FR-003**: The largest possible use of a request (one request, its tokens and its cost) MUST be held in that count before the request is
  sent, in one step with the look at the limit; after the answer the real use MUST replace it.
- **FR-004**: The count MUST go on when a run ends, is cancelled or is resumed, and when a limit, a price, the model or the song changes. It
  MUST start anew only with a new window.
- **FR-005**: A request that did not leave the computer MUST NOT be counted.
- **FR-006**: A refused request MUST send nothing and MUST name the limit, its value and what is used. When a request on its way is part of
  what is used, the message MUST say so.
- **FR-007**: No request is sent again by itself, no other provider takes over, and an unknown limit stays a refusal (MG-4379).
- **FR-008**: Every page that takes the studio's spend safety MUST get the limits of the parameters page without asking for them, so that no
  page can leave them out.
- **FR-009**: Every request MUST still be entered in the open song's cost record before it is sent (MG-833, MG-4287).
- **FR-010**: The acceptance tests MUST use the studio's own connections with a stand-in provider and MUST fail when the composer session
  takes its limits and its count as it does today (planted fault). At least one goes through the window's button and reads the text shown.

### Key Entities

- **Limits**: requests, tokens and cost of the Provider studio; requests and tokens of the parameters page. The stricter value holds.
- **Count**: what was used since the window opened, per way, and what is held for requests on their way.
- **Song's cost record**: unchanged; one entry per request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a limit of N, the flow and the composer session send N requests in all: 0 more, in each order and after a resume.
- **SC-002**: With simultaneous sends from both, 0 requests beyond N in 20 repetitions.
- **SC-003**: With a cost limit, the cost booked for both together is never above the limit.
- **SC-004**: With the fault planted, each of the five acceptance groups fails: resume, parameters-page limit, ordinary run, at the same
  time, cost.

## Assumptions

- "Session" in "Requests per session" means the time since the window was opened, as MG-4280, MG-4287 and MG-4354 decided.
- MG-4354 decided that each page keeps its own count. For the flow and the composer session this feature replaces that by one count, on the
  lead's instruction. The AI verbs (their own connection), Generate > Compose, the connection test, the status check and the batches keep their own counts; that is reported.
- A changed parameters-page limit reaches a connection that is already open with MG-4354, not here.
- The request limit of the Models panel is checked by the consent for each connection, as before; MG-4354 changes that.
- Existing tests with a stand-in provider and no real one are the evidence; no real request is made.
