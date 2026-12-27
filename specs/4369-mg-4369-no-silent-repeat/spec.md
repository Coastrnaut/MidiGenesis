# Feature Specification: Claude Code never repeats a request by itself unnoticed (MG-4369)

**Feature Branch**: `feat/mg-4369-no-silent-repeat`

**Created**: 2026-12-23

**Status**: Draft

**Input**: User description: "MG-4369 Claude Code never repeats a request by itself unnoticed." Sources: the lead's ruling and
Music's wish in MidiGenesis-tmp/alloc-after-q.md (MG-4369, 2026-12-23); research's ruling of 07:46 EST relayed by the lead
(the field `repeats`, the variable outside the isolation list); research's desk note
docs/lab/research-review-audit/safe-repeat-note.md on research/paper. The owner's rule: no automatic resend of uncertain
requests.

## Background

Claude Code sends a request again by itself when the server gives an error, the request times out or the connection
breaks, up to 10 times by default (its error page). Before each repeat it writes a `system/api_retry` line into its stream
(attempt, the most it will try, the wait, the error and the HTTP status if there was one). The product passes no limit, and
its readers count these lines among "unknown events". Research counted 3 such repeats in 923 factory sends of 2026-12-20
(error "unknown", no status): their records say attempt 1 and class ok, so "sent once" was wrong for them. The songs stay valid.

## Clarifications

### Session 2026-12-23

Autonomous run (lead's standing rule): each answer is the recommended default, recorded here.

- Q: Which shapes of a stream count as a network fault, when the words are unknown? → A: Two shapes by structure only: (A)
  Claude Code's error mark without an HTTP status; (B) the stream began (init seen) but has no result line and the program
  ended with a non-zero exit by itself (not by the product's wall limit, cancellation or Offline, which keep their own
  outcomes). Every other shape keeps today's outcome.
- Q: Is a variable of the person's own named even when its value is 0? → A: Yes; the name goes into `not_passed` whenever
  the parent environment held it, whatever its value; the value is never written.
- Q: What does a factory run do after a network fault? → A: The cell stays uncertain and is never sent again by itself; the
  run pauses like a rate limit and then goes on with the cells not yet sent; the faulted cell is sent again only by the
  person's "again", which names the possible second charge.
- Q: When is the number of repeats shown with the result? → A: In text only when above 0 ("Claude Code repeated the
  request N times: ..."); in JSON outputs always when it was measured, absent when not measured.

Lead's decisions of 2026-12-23 (after the plan, ca0a2ac8bf):

- The Ask view's approval names the program's sum (as the Run page does since cd78d953e5); an empty or unreadable sum is
  never a match: the consent is stale and the person is asked again.
- The studio's consent wording is the owner's text and is not changed; old studio consents stay valid, because the change
  only makes "nothing is resent" truer and widens nothing. The guide says "asked for, not confirmed" and that repeats were
  possible before; it never claims that the consent text says so.
- That the studio stores the consent wording's hash and never compares it is a finding of its own (MG-4374), not part of
  this feature.
- The count stays visible to the person: if a repeat happens in spite of the 0, the studio and the factory's status say so
  in plain words.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A repeat is never hidden (Priority: P1)

A person (or Music, or research) reads a song's record after a send through Claude Code and sees how often Claude Code sent
the request again by itself, with the error and the status of each repeat, on every route that starts Claude Code: the
factory, the studio's song flow and AI panel, and the experiment lanes.

**Why this priority**: the record must not say "sent once" when the program sent more than once; a repeat can be charged.

**Independent Test**: a made-up stand-in stream with two `system/api_retry` lines is read on each route; its record names 2
repeats with their errors and statuses; a stream without such a line names 0.

**Acceptance Scenarios**:

1. **Given** a stream with two repeat lines (error "unknown" without a status; error "rate_limit" with 429), **When** the
   send ends, **Then** the record's `repeats` says count 2 and lists both lines with error and status, and the song's
   answer is kept as before.
2. **Given** a stream without a repeat line, **When** the send ends, **Then** `repeats` says count 0 ("measured, none").
3. **Given** a record written before this feature, **When** any reader or tool opens it, **Then** it reads as before; the
   missing `repeats` means "not measured", never 0.
4. **Given** a record with repeats, **When** the result is shown (factory status, the studio's result, the lane's report),
   **Then** the number of repeats is shown with it.

---

### User Story 2 - The number of repeats is chosen on purpose (Priority: P1)

Every start of Claude Code gets the number of repeats it may make: 0. A value set by the person or by a caller never
replaces it; its name (never its value) is written in the record. The record says the number asked for and that it is not
confirmed yet.

**Why this priority**: 0 follows the owner's rule; any other number needs the owner.

**Independent Test**: the stand-in program records its environment; on each route it holds CLAUDE_CODE_MAX_RETRIES=0, also
when the parent environment holds 7 or the caller's variables hold 5; the record names the variable that was not passed.

**Acceptance Scenarios**:

1. **Given** any route, **When** Claude Code is started (a send, the version or help check, the usage reading, a tool loop),
   **Then** its environment holds CLAUDE_CODE_MAX_RETRIES=0.
2. **Given** the person's own CLAUDE_CODE_MAX_RETRIES=7, **When** a song is sent, **Then** 0 is passed, the record's
   `repeats.not_passed` names CLAUDE_CODE_MAX_RETRIES, and 7 is written nowhere.
3. **Given** a caller that adds CLAUDE_CODE_MAX_RETRIES=5 to the variables, **When** Claude Code starts, **Then** it gets 0.
4. **Given** any record or lane plan of a Claude Code send, **When** it is written, **Then** it holds `repeats` with
   `limit_requested` 0 and `limit_confirmed` false.

---

### User Story 3 - A network fault says what it is and what had come back (Priority: P2)

With no repeats, a short network fault ends the send. The record names it as a network fault (its own class), says
whether anything had come back before the break (nothing, part of the text, usage figures only) and says that whether the
request was processed is unknown. It is never sent again by itself; the factory's waiting and the person's "again" take over,
and both say that a repeat can cost again. A refusal by the server (429, 529) stays a refusal.

**Why this priority**: Music asked for it; it decides whether a song may be rerun, which needs the owner's yes.

**Independent Test**: made-up streams in which Claude Code marks an error without an HTTP status, after nothing, after part
of the model's text and after usage figures only; one with the same words but without the mark; one 429 and one 529.

**Acceptance Scenarios**:

1. **Given** a stream that ends with Claude Code's error mark and no HTTP status, nothing having come back, **When** the send
   ends, **Then** the class is network, the state uncertain, `network.came_back` "nothing", one attempt only.
2. **Given** the same after part of the model's text (or after usage figures only), **Then** `came_back` is "text" (or
   "usage"), and the text is not taken as a reply.
3. **Given** a stream with the words of a connection error but without Claude Code's error mark, **Then** the outcome is
   the one it had before this feature; it is not called a network fault.
4. **Given** a server refusal with 429 or an overload with 529, **Then** the send is refused (class rate_limit), as before.
5. **Given** a network fault in a factory run, **When** the person asks for it again, **Then** the question says that it
   may already have been processed and that sending it again can cost again.

### Edge Cases

- A repeat line followed by a complete answer: the answer is kept; only the count changes.
- A repeat line after part of the model's text (Claude Code repeats after thinking, not after a finished text block): counted
  the same; the joining rules for continued answers are unchanged.
- MG-4119's retry after a safety stop (`refusal_retry`) is no `api_retry` line; it keeps its own count.
- A stream that began and ends with no result line after the program exited non-zero by itself: network (FR-009 B); the
  same after the product's wall limit, cancellation or Offline keeps its own outcome; any other unknown shape is never called
  network on a guess.
- unknown_events drops by the counted lines in new records; the record's description says so; a reader that adds up fields
  of old and new records still works (no field is removed or renamed).
- A lane that is resumed on a new build says so in its record (research's ruling).
- A running lane keeps the build it started with; the limit applies from the next drop.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every reader of a Claude Code stream (the shared stream reader and the factory's reading of the stream) MUST
  count each `system/api_retry` line and keep, for each, its error and HTTP status (null when none); the lines are no
  longer counted as unknown events.
- **FR-002**: Every record of a Claude Code send (the cell record of every route, the factory's attempt record, the
  experiment lane's records) MUST hold `repeats`: `limit_requested` (0), `limit_confirmed` (false), `count`, `lines`
  (attempt, error, status) and `not_passed` (variable names, never values). It sits beside `isolation`; the isolation list
  keeps its four names.
- **FR-003**: Records written before this feature MUST stay unchanged and readable; an absent `repeats` means "not
  measured".
- **FR-004**: Every child environment of Claude Code MUST hold CLAUDE_CODE_MAX_RETRIES=0, set by one shared function used by
  every route, the tool loop included.
- **FR-005**: A value of CLAUDE_CODE_MAX_RETRIES from the parent environment or from a caller's variables MUST NOT reach
  Claude Code; when the parent held one (any value, 0 included), its name goes into `repeats.not_passed`; the value is never
  written.
- **FR-006**: The experiment lane's plan MUST hold `repeats` (`limit_requested` 0, `limit_confirmed` false) beside
  `isolation`; a lane resumed on a new build says so in its record.
- **FR-007**: The result shown to the person (factory status, the studio's result line, the lane's report) MUST show the
  number of repeats in plain words when it is above 0, saying that Claude Code repeated the request although 0 repeats were
  asked for; JSON outputs hold it whenever it was measured and leave it out when not.
- **FR-008**: A network fault MUST end the send with its own failure (`cli.network`) and factory class network, state
  uncertain, never retryable by itself, with `network.came_back` "nothing", "text" or "usage".
- **FR-009**: A network fault MUST be found by the stream's structure only: (A) Claude Code's error mark on its own message
  with the error class `unknown` (the field `error`, not the words), and no HTTP status on that message or the result (another
  class, such as `max_output_tokens`, and `terminal_reason` "api_error" alone are known endings and keep today's outcome;
  an error class not known here, without a status, is `cli.uncertain`, never a network fault); or (B) a stream that began but has no
  result line, from a program that ended by itself with a non-zero exit (not the product's wall limit, cancellation or
  Offline). Words may be recorded as a supporting note but never decide alone; any other shape keeps the outcome it has today.
- **FR-010**: 429 and 529 MUST stay refusals of the server (class rate_limit, state refused), as today.
- **FR-011**: After a network fault the factory MUST keep the cell uncertain, pause like a rate limit and then go on with
  the cells not yet sent; the faulted cell is sent again only by the person's "again". The rerun question and the guides MUST
  say that the request may have been processed and that a repeat can cost again.
- **FR-012**: The guides MUST say "CLAUDE_CODE_MAX_RETRIES=0 asked for, not confirmed" until one start that rides along with
  an already approved real send has shown what 0 does; `limit_confirmed` stays false until then.
- **FR-013**: No approved plan hash changes silently: the factory's plan hash does not cover the environment, and a new
  program makes an earlier consent stale (consent.stale "binary"). This MUST hold on every factory entry point: the command
  line, the Run page and the Ask view each write the program's sum into the consent and pass it to the run; an empty or
  unreadable sum, on either side, is never a match (stale "binary", the person is asked again).
- **FR-014**: Only 0 is allowed; another number is an exception to the owner's rule and is not offered.
- **FR-015**: The studio's consent wording MUST stay unchanged; the guide MUST NOT claim that the consent text promises no
  repeats by Claude Code.

### Key Entities

- **Repeats**: what was asked for (`limit_requested`), whether it is confirmed (`limit_confirmed`), what was seen (`count`,
  `lines` with attempt, error, status) and which variables of the person's own were not passed (`not_passed`).
- **Network fault**: a send ended by a break, with what had come back (`came_back`) and the note that processing is unknown.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the made-up stream with two repeat lines, every route's record names 2 repeats with both errors and
  statuses; for a stream without one, 0.
- **SC-002**: On every place that starts Claude Code, the started program's environment holds CLAUDE_CODE_MAX_RETRIES=0 in
  100% of the test starts, also with a planted 7 (parent) or 5 (caller).
- **SC-003**: Planted faults are caught: the variable not passed, a repeat line not counted, and the Ask view's approval
  without the program's sum (in each case a test turns red). There are two readers of the stream, so a repeat line not
  counted is two faults with one test each: the provider's reader (claude_cli_stream.cpp) turns test_claude_cli_stream red,
  and the factory's reader (factory_join.cpp) turns cli.factory_cli_retries red.
- **SC-004**: For the three network-fault streams, the class is network with the right `came_back`; for the words-only stream
  and every existing stream fixture, the outcome is unchanged.
- **SC-005**: Old records (written before this feature) read and display byte-for-byte as before.

## Assumptions

- (Research ruling 262, 2026-12-23) The class `unknown` as the mark of a broken connection is an assumption: it occurs in
  none of the 923 saved streams (807 finished, 76 output limit, 34 usage limit, 2 safety refusals, 4 without a result line,
  all four stopped by the program itself). A stream the program itself stopped (time limit, cancel, closing) keeps that
  outcome although it has no result line.

- Claude Code honours CLAUDE_CODE_MAX_RETRIES (its environment page names it); what 0 does is not described there and stays
  "asked for, not confirmed" until a real start shows it (FR-012). No `claude` and no provider is started for this feature.
- The words Claude Code writes for a network fault without a repeat are unknown; the made-up streams use assumed words and
  only the structure decides.
- Research found no hash that covers the lane plan's isolation list, so the lane plan may change in the same commits.
- MG-1364 AC-1 (resend only with an idempotency key) is amended separately as a note; no provider documents such a key.
- MG-4374 (the studio's consent wording hash is stored but never compared) is out of scope here.
- The change reaches Music's branch round2/factory-2 by a cherry-pick of this feature's factory commits; it applies from the
  next drop, never in a running lane, and Music is told the build first.
