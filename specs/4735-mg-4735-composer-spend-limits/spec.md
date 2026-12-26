# Feature Specification: every paid page of a window shares one limit and one count (MG-4735)

**Feature Branch**: `feat/mg-4735-composer-spend-limits`

**Created**: 2026-12-25

**Status**: Draft

**Input**: "The composer session follows the same spending limits as the AI song flow, and both draw on one count per window and kind of
AI." Widened by the lead on the same day: one count that every paid page of the window books into before it sends, with the stricter of the
two pages' limits. Fault found by reading at a29f9a7077, not seen in a run: the AI song flow takes the stricter of the Provider studio's
limits and the limits on the parameters page ("Requests per session", "Token budget per session"). Other pages take the Provider studio's
only, and nearly every page has a count of its own.

**What the fault costs today**

| Page | Limits it follows today | Its count today |
|---|---|---|
| AI song flow, with its AI actions (Vary, Regenerate, edits of a selection) | both pages | its own; starts again when a price, a limit or the song changes |
| AI verbs | both pages | its own |
| Composer session, new and resumed runs | Provider studio | its own |
| Generate > Compose, Claude and local model | Provider studio | its own |
| Test connection | Provider studio | its own |
| Status check and batches of the Provider studio | Provider studio | one of their own |

With a limit of N requests, a person who uses all of them can be charged for N on each page. With no limit in the Provider studio and N on
the parameters page, four of these pages do not stop at a token limit N at all. A request limit typed there is also copied to the Models panel,
which stops each connection at N, so it holds for each connection but not for all of them together.

## Clarifications

### Session 2026-12-25 (documented defaults; nobody could be asked)

- Q: Do requests that were used before an interruption still count after "Resume interrupted run"? → A: Yes, in the same window: the count
  belongs to the window, not to the run (FR-004).
- Q: Do they still count after the program was closed and opened again, and do two open windows share a count? → A: No. Each window has its own count,
  which starts when it opens (MG-4354, lead, 2026-12-23: "the count stays per window"). A count that outlives the program would need a word
  and a reset for the person, and is a new feature. Reversible; reported to the lead.
- Q: What happens when a request on its way holds the rest of the limit while another page wants to send? → A: The second request is
  refused and nothing is sent; it does not wait, and the message says that a request on its way is counted (FR-006). Two pieces of work of the
  same page still take turns, as before: two plans of Generate > Compose, and the flow with its own AI actions.
- Q: What does a local model do? → A: The same rule with its own count. The parameters page sets no request or token limit for it by itself,
  so nothing changes until the person sets one (FR-001, FR-002).
- Q: What becomes of the work whose request a limit refuses? → A: Ruling 282 (lead, reversible): a role of a composer run may go on offline, but
  this is announced: the log names the role and the limit, and before the person approves anything the result says how many roles were done offline and
  why. Nothing is asked again by itself (FR-011).
- Q: Does that announcement last until the person approves? → A: Yes. It is stored with the session, each change made offline is marked in its
  own row, and it is shown after a restart and after Cancel (outside judgement J4735b, FR-011). It is stored together with each change, so that it is
  there too when the program ends while the run is going (J4735c).
- Q: How does the person know that the count starts with the window? → A: Both pages that hold a limit say "since this window opened", and so does the
  refusal. They also say that Claude Code is not counted (J4735b, FR-012).
- Q: What holds when the parameters page is stored but cannot be read? → A: Paid requests are refused with the reason. It is never taken for "no
  limit" (J4735b, FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A resumed run gets what is left, not a new limit (Priority: P1)

A person allows N requests. The AI song flow used N-1 of them when the run was interrupted. They press "Resume interrupted run". One more
request leaves the computer. After that the session says that the request limit is reached.

**Why this priority**: these are paid requests. A limit that starts again when a run is resumed is no limit.

**Independent Test**: the studio window with a scripted stand-in for Claude that counts the requests that reach it: N-1 requests in the
flow, an interrupted run, the button, and the text of the session's log.

**Acceptance Scenarios** (N is at least 2):

1. **Given** a request limit of N in the Provider studio, N-1 requests used in the flow and an interrupted run, **When** the person presses
   "Resume interrupted run", **Then** exactly 1 more request is sent, and the log names the request limit, N, what is used, where the limit
   is set, and that nothing was sent for the refused request.
2. **Given** no limit in the Provider studio and N requests per session on the parameters page, **When** the same happens, **Then** the
   number of requests is the same and the log names the parameters page.
3. **Given** a cost limit that has room for one more request, **When** the person resumes the run, **Then** exactly 1 more request is sent
   and the log names the cost limit.
4. **Given** a token limit on the parameters page that has room for one more request, **When** the person resumes the run, **Then** exactly
   1 more request is sent and the log names the token limit.
5. **Given** the program was closed after the interruption and opened again, with a limit of 2 on the parameters page and 1 request used in
   the new window, **When** the person resumes the run, **Then** exactly 1 more request is sent.

---

### User Story 2 - Every page draws on the same limit (Priority: P1)

A person uses several pages of one window, one after the other. What one page used is gone for all others, and each stops at the same limit.

**Why this priority**: this is the more frequent way, and it has the same hole.

**Independent Test**: as in story 1, with a new run instead of a resumed one, in the other order, and with each other page.

**Acceptance Scenarios**:

1. **Given** N-1 of N requests used in the flow, **When** the person starts a composer run that would send more, **Then** exactly 1 more
   request is sent. This holds for a request limit in the Provider studio, a request or token limit on the parameters page and a cost limit.
2. **Given** a composer run used all N requests, **When** the person asks the flow for a plan, **Then** nothing is sent and the flow's
   message names the limit, N and its place.
3. **Given** both places hold a limit, **When** the run is made, **Then** the smaller one holds and the message names the place of that one.
4. **Given** N requests are used, **When** the person uses an AI verb, Generate > Compose, Test connection, the status check or a batch,
   **Then** nothing is sent and the page says so.
5. **Given** a limit on the parameters page only, **When** the person uses Generate > Compose or the connection test, **Then** that limit
   holds there too (FR-008).
6. **Given** a song that can be written, **When** pages send, **Then** the song's cost record has one entry for each request that was sent (FR-009).
7. **Given** a limit that was lost or cannot be read, or an answer that failed, **When** a page would send, **Then** a lost limit refuses the
   request, a failed one is not sent again by itself, and no other provider is contacted (FR-007).
8. **Given** N-1 requests used in the flow and a limit of N on the parameters page, **When** the person opens the Provider studio or the parameters page, **Then** both say
   that the limits count what all pages used since this window opened and that Claude Code is not counted; the studio shows N-1 requests and the limit N, and
   a batch offer says what is left after the use of all pages (FR-012).
9. **Given** the flow or an AI verb has sent a request, **When** the person lowers or raises the limit on the parameters page, or that page can no longer be read, **Then** the
   very next request follows it, and a verb's preview from before the change can no longer be sent (FR-001, FR-007).

---

### User Story 3 - Two pages at the same time never pass the limit together (Priority: P1)

A person starts a composer run while another page is still waiting for an answer. Together they send no more than N requests, and never send
one that could go past the cost limit by the estimate made before it is sent.

**Why this priority**: two pieces of work that both look at the same rest before either has used it would each spend it.

**Independent Test**: one page's request is held on its way while a second page sends; and many simultaneous sends with a limit of N. The
stand-in counts what reaches it.

**Acceptance Scenarios**:

1. **Given** a limit of N requests, **When** the flow and the composer session send at the same time, **Then** exactly N requests are sent
   in all. The same holds for each other page together with the composer session or with the flow.
2. **Given** a cost limit with room for one request, **When** the flow's request is still on its way, **Then** the composer session's
   request is refused, and the message says that a request on its way is counted.
3. **Given** that request ends and cost less than its estimate, **When** the composer session sends again, **Then** the unused
   part is available again.

---

### User Story 4 - The person learns what was not done by the AI (Priority: P2)

A limit stops a composer run in the middle. The roles that got no answer do their work offline. The person sees this before they approve.

**Why this priority**: a change that looks like the model's and is not would mislead the person about what they paid for.

**Independent Test**: a run with a limit that stops it, and the text beside the changes that wait for approval.

**Acceptance Scenarios**:

1. **Given** a limit that refuses requests of a run, **When** the run ends, **Then** the session's text says how many roles were done offline,
   which ones and why, and that nothing is asked again; the log names each role with its limit.
2. **Given** the same run without a limit, **When** it ends, **Then** no such sentence appears.
3. **Given** a run that a limit stopped and changes that wait for approval, **When** the program is closed and opened again, **Then** the session's text
   still says it, and the same changes are marked as made offline in their rows.
4. **Given** the same run, **When** the person presses Cancel while nothing runs, **Then** the sentence and the marks are still there.
5. **Given** the request limit of the Models panel stops the run, **When** it ends, **Then** the same sentence appears and names the Models panel.
6. **Given** a run in which a limit has stopped a role and whose changes are stored as they arrive, **When** the program is killed while the run is going and the song is
   opened again, **Then** the session's text says it, each stored change that was made offline is marked, and approving one names the offline engines as its maker
   and not the provider.

### Edge Cases

- The program is closed and opened again: a new window starts a new count. The song's cost record still shows both periods, and the "Cost and tokens" panel
  shows it. A batch that is still open is kept with the song: when the song opens, the batch counts at its estimate in the new window too, because
  its results are booked there.
- The Provider studio's settings or the parameters page cannot be read: paid requests are refused with the reason until the person confirms the limits or connects again.
- A key file holds several accounts and the first key is rejected (HTTP status 401 or 403): the same request goes out with the next key, as
  before. It counts once. A rejected key is normally not billed.
- A model on this computer fails and the person accepts the offer to send the one request to Claude: it counts for Claude.
- Two windows: each has its own count and its own N. This is as before and is told in the guide.
- The person changes a limit, a price, the account, the model or the song between two requests, or a connection is built anew: the count goes on.
- The person changes from Claude to a model on this computer, or back: each way keeps its own count. With a paid local-compatible server, a
  person can therefore use the limit once on each way; as before, and told in the guide.
- A composer run that is going keeps the limits it started with, from both pages. A changed limit holds from the next run; both pages say so.
- A run is cancelled while its request is on its way: the request counts.
- A composer run is paused (MG-4749): it holds nothing while it waits, and other pages can use the rest. A request that was on its way when the person paused stays held until
  its answer. After Resume the run may meet the limit; its roles then go on offline and are announced.
- A request does not leave the computer (refused, or it failed before sending): it does not count, and what was held for it is free again.
- A request was sent and the connection broke, so that nobody knows what became of it: it counts at the estimate made before sending.
- The provider answers with an error (HTTP status 400 or higher) and reports no use: it counts as one request without tokens and cost.
- The answer is good but reports no use: it counts at the estimate made before sending.
- A billable model has no price: the request is refused with or without a cost limit, unless the person allowed sending without a price; the message asks
  for the price. When it is allowed and a cost limit is set, the message says that the limit cannot be checked. A stand-in and a local model are not billable.
- A cost limit is set and an earlier request had no price: every later request is refused until the window is closed, also when the person
  entered a price since. Before this feature, entering a price started the flow's count anew. The message names the way out: remove the cost
  limit, or open the studio again. When the request without a price is an open batch, opening again does not help; the message then says to get its results.
- The currency of the prices is changed: amounts before and after are added as numbers; nothing is converted. As before within one page.
- No limit is set anywhere: every page sends as before.
- A batch is open: it counts once, at its estimate, until its results are booked, for every page of the window. A refusal then says "with a batch that is
  still open". A batch with exactly enough room is sent.
- Several roles went offline for different reasons: the session's text gives the first reason and points to the log, which has each.
- An open answer to a request that was sent before the interruption: the person decides about it as before; nothing is sent again by itself.
- Claude Code (the subscription way) has its own usage guard, is not paid per request, and stays outside the count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every page that sends a paid request MUST follow the stricter of the Provider studio's limits and the limits on the
  parameters page, for requests and tokens, and the Provider studio's cost limit. A changed limit holds from the next request, lowered or raised, also where a page
  keeps its connection or a preview from before; only a composer run that is going keeps the limits it started with.
- **FR-002**: There MUST be one count per window and way (Claude, local model). Its members are: the AI song flow with its AI actions (Vary, Regenerate, edits
  of a selection), the AI verbs, the composer session with new and resumed runs, Generate > Compose, Test connection, the status check and
  the batches. Only Claude Code is left out, because it has its own usage guard and no price per request.
- **FR-003**: Before a request is sent, one request, the upper estimate of its input, its maximum output and the cost of both at the
  person's prices MUST be held in that count, in one step with the look at the limit; after the answer the real use MUST replace it. For a
  batch the same holds for all its requests together, and one place decides whether it fits.
- **FR-004**: The count MUST go on when a run ends, is cancelled or is resumed, and when a limit, a price, the account, the model or the song
  changes. It MUST start anew only with a new window. The one
  exception is a batch that is still open: it counts in each window that opens its song, until its results are booked.
- **FR-005**: A request that did not leave the computer MUST NOT be counted, and what was held for it MUST be free again. A request whose
  fate is unknown MUST keep what was held.
- **FR-006**: A refused request MUST send nothing. Every page MUST show the same sentence, with the kind of limit, its value, what is used, that
  nothing was sent and where the limit is set. When a request on its way is part of what is used, the sentence MUST say so. It MUST
  fit in one line of the session's log (300 bytes) together with the role's code.
- **FR-007**: No request is sent again by itself, no other provider takes over, and a limit that is stored but cannot be read is a refusal with its
  reason, on both pages (MG-4379). The one exception is the next key of the person's key file after HTTP status 401 or 403.
- **FR-008**: A page MUST get both pages' limits and the window's count from one place, without asking for them, so that no page that enters its
  requests in the song's cost record can leave them out.
- **FR-009**: Every request MUST still be entered in the open song's cost record before it is sent (MG-833, MG-4287).
- **FR-010**: The acceptance tests MUST use the studio's own connections with a stand-in provider and MUST fail when the pages
  take their limits and their counts as they do today (planted fault). At least one goes through the window's button and reads the text shown.
- **FR-011**: When a limit refuses a role's request in a composer run, the role MAY go on offline. The log MUST name the role and the limit, and
  the session's text MUST say before any approval how many roles were done offline, which and why. This MUST be stored with the session and be
  shown after a restart and after Cancel, also when the program ends while the run is going, and each change made offline MUST be marked in its row. Approving such a change
  MUST name the offline engines as its maker. The request limit of the Models panel is
  included. Nothing is asked again by itself.
- **FR-012**: Both pages that hold a limit MUST say that it counts what all pages used since this window opened, and that Claude Code is not counted. The Provider
  studio MUST show what all pages used and the limits that hold from both pages, and the batch offer MUST take it off what is left.

### Key Entities

- **Limits**: requests, tokens and cost of the Provider studio; requests and tokens of the parameters page. The stricter value holds.
- **Count**: what was used since the window opened, per way, what is held for requests on their way, and what batches used or may still use.
- **Song's cost record**: unchanged; one entry per request. It is evidence and not the barrier: there may be no song, a song
  that cannot be written, or a second song with a record of its own.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a limit of N, all pages of a window send N requests in all: 0 more, in each order and after a resume. The next key of a key file (FR-007) is not
  a second request.
- **SC-002**: With simultaneous sends from the flow and the composer session, 0 requests beyond N in 20 repetitions; and 0 for each other
  page held on its way together with one of the two.
- **SC-003**: With a cost limit, no request is sent when what is booked and held plus the estimate made before sending is above the limit. The
  real cost can be higher only by what the provider charges above that estimate.
- **SC-004**: With the fault planted, each of the acceptance groups fails: resume, parameters-page limit, ordinary run, at the same
  time, cost, and each other page, the sentence, and the offline roles.
- **SC-005**: On every page the refusal shows the kind of limit, its value, what is used, "nothing was sent" and the place of the limit.
- **SC-006**: A batch with exactly enough room is sent and one with one unit too little is not, also while another batch is open.
  One other refusal stays (MG-1330): with a cost limit, everything is also counted as if nothing were cached, and a batch that would pass the limit in that count is refused.
  Its text begins with "counted as if nothing were cached" and has the limit, the amounts and the place.

## Assumptions

- "Session" in "Requests per session" means the time since the window was opened, as MG-4280, MG-4287 and MG-4354 decided.
- People who never set a limit notice this: for a connected Claude model the parameters page sets 50 requests and 2,000,000 tokens by itself.
  These now hold for all pages together, the composer session included. The guide says so.
- The request limit of the Models panel is checked for each connection, as before, and its refusal has the same sentence; MG-4354 makes it a limit of the window.
- The cost journal of the AI verbs, which never starts anew, stays as an additional limit of that page.
- Existing tests with a stand-in provider and no real one are the evidence; no real request is made.

**When MG-4354 joins** (its branch is not joined; whoever joins second does this):

| MG-4354 has | Decision |
|---|---|
| a count for each song page | goes; the window's count stays the only one |
| the line that gives each song page its count | goes; if it survives the merge, the separate counts are back, and the tests of this feature turn red |
| budget sessions of its own for composer runs, Generate > Compose and Test connection | go, for the same reason |
| a total of its own in the Provider studio | goes; the studio reads the window's count |
| the Models panel's request limit as part of the limits that are read again | comes in; the sentence must then name the Models panel as the place when that limit is the smallest |
| the status check's own reduced limits beside the limits that are read again | the limits that are read again hold; the status check passes none of its own |
| limits that are read again while work runs | stay, and then also stop a composer run that is going. This is the one rule of this feature that changes: the edge case about a run that is going, the words "keeps the limits it started with" beside the limits and in the guide, and the test of T030 change with it |
| its own codes for a cost that cannot be checked, and its own sentences | the codes come in; the sentence of FR-006 stays the one shown on every page |
| tests of a count per page | are changed to the window's count; the tests of this feature stay in the gate tier, and only the one of T030 changes (row above) |

**When MG-4749 joins** (Cancel and Pause reach a paid run; its branch contains this one): its gate asks before the budget layer looks, so a paused run holds nothing. When it stores the answers of a
run that is closed while it is held, the marks and the reasons of offline roles go with them, as FR-011 says. Whoever adds a pace or a repeat after a rate limit must ask before the amount is held.
