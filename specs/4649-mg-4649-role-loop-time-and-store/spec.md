# Feature Specification: A role's tool loop keeps its time budget

**Feature Branch**: `feat/mg-4649-role-loop-time-and-store`
**Created**: 2026-12-28
**Status**: Draft
**Input**: MG-4649 (gap row MG-611, money). A role's tool loop checks its calls and output tokens before each turn, but its time
budget only marks a late answer (MG-832), so a loop goes on sending paid turns after its time is spent. Acceptance follows
research's outside reading (ledger notes 2026-12-25, group L, SPLIT).

## Clarifications

### Session 2026-12-28

- Q: When a role's loop is refused for time, does the role go on offline, or does the run stop at that role? → A: Exactly as when the
  loop's call or token limit refuses (MG-4735, ruling 412): in a first run the role is done offline and named among the roles a limit
  stopped, with the time sentence; in a resumed run the run stops at that role, keeps it open and sends nothing more until the
  person's Resume. Either way no request is sent after the refusal (corrected in the same session after reading the coordinator:
  a first run never stopped at a role for a limit, and changing that is outside this feature).
- Q: For a loop with no record in the song (in memory, a free model or no task), where does its time start? → A: At the first
  request that loop sends in this run, measured by the loop itself; such a loop can't be resumed, so a time refusal ends it and
  the run stops as above.
- Q: How large is the new time budget a Resume gives? → A: The same size as a first start, worked out from the run's parameters
  at the moment of the Resume (FR-001); time spent before the Resume does not reduce it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A loop whose time is spent sends nothing more (Priority: P1)

A person runs the AI song flow with a paid model. A role (for example the arranger) works in a tool loop: it asks the model,
uses a tool, asks again. Each turn may cost money. The run gives each role a time for its loop (one request's time times its
turns, unless the run's parameters set it; there is no setting a person sees, see Assumptions). When that time is used up, the role
asks the model nothing more; what it already proposed stays, and the person sees that the role stopped because its time ran out.

**Why this priority**: today the loop keeps sending paid turns after its time is spent; only the call and token budgets stop it.
This is the money fault the feature closes.

**Independent Test**: a role loop with a test clock and a fake provider; the clock passes the loop's time budget after turn 2.
Turn 3 is not sent, the role ends with the code budget.time, and the proposals staged in turns 1-2 are kept.

**Acceptance Scenarios**:

1. **Given** a role loop with a time budget of 600 seconds whose first request went 601 seconds ago, **When** the loop is about to
   send its next turn, **Then** nothing is sent, the role ends with budget.time, and the proposals staged earlier are kept.
2. **Given** the same loop at 599 seconds, **When** it is about to send its next turn, **Then** the turn is sent.
3. **Given** a loop at exactly its time budget, **When** it is about to send, **Then** nothing is sent (at or over the budget stops).
4. **Given** one turn whose answer took longer than one request's time (maxMillis) while the loop's total is still under its
   budget, **When** the loop goes on, **Then** that late answer is kept and marked late (MG-832) and the next turn is sent.
5. **Given** no loop time budget set, **When** the loop runs, **Then** its budget is one request's time multiplied by the turns
   of the loop, the same way the loop's token budget is made.

---

### User Story 2 - Time counts only for requests of this run (Priority: P1)

A person resumes an interrupted run. Turns that an earlier run already sent are replayed from the song's record and not sent
again. Those replayed turns cost no time in this run. The loop's time starts with the first request this run sends.

**Why this priority**: counting the earlier run's time, or the time the app was closed, would stop a resumed loop before it sends
anything, or wrongly; counting nothing would give a resumed loop unlimited time.

**Independent Test**: a resumed loop with two replayed turns recorded an hour earlier; the test clock starts at the resume. The
first new turn is sent; the time budget is measured from that first new request.

**Acceptance Scenarios**:

1. **Given** a resumed loop whose earlier turns were recorded an hour ago, **When** it sends its first new turn, **Then** the turn
   is sent, and the loop's time counts from that request.
2. **Given** a loop that only replays recorded turns and sends nothing, **When** it ends, **Then** no time was counted and it was
   never refused for time.

---

### User Story 3 - No more paid turns without the person (Priority: P2)

A loop stopped by its time budget never sends again by itself: not on reopening the song, not on the next start. In a first run the
role is then done offline and named among the roles a limit stopped, and the run goes on without that loop. In a resumed run the run
stops at that role and stays open in the song's record; only the person's Resume goes on with it, with a new time budget, and its
text says that it sends paid requests.

**Why this priority**: the person decides whether more money is spent; nothing resends on its own (constitution: no automatic
resend).

**Independent Test**: stop a resumed run's loop by time, close and reopen the song: nothing is sent. The run's status names the
role and that its time ran out; the Resume text names paid requests. After Resume the loop sends again with a fresh time budget.

**Acceptance Scenarios**:

1. **Given** a resumed run stopped at a role by time, **When** the song is closed and opened again, **Then** nothing is sent and
   the run is still open in the record.
2. **Given** a resumed run stopped at a role by time, **When** the person reads the run's status, **Then** it names the role, that
   its time ran out, that nothing more was sent and that the run is kept. **Given** a first run, **Then** the role is listed among
   the roles a limit stopped, with the time sentence.
3. **Given** a paid model, **When** the Resume text for a run stopped by time is shown, **Then** it says that resuming sends paid
   requests.
4. **Given** the person chooses Resume, **When** the loop goes on, **Then** its time counts from the first request of that Resume.

### Edge Cases

- The clock goes backwards (a test clock or a clock change): a negative elapsed time counts as zero, never as time left over.
- A turn already sent when the time runs out: its answer is kept (MG-832); only the next send is refused.
- The call or token budget and the time budget are both spent: nothing is sent; the first check that refuses names the reason
  (calls, then tokens, then time).
- A model on this computer (not paid per request): the same time budget holds; its words say nothing about paid requests.
- The loop's time budget is larger than any possible run: it never refuses; no overflow when one request's time is multiplied by
  the turns.
- A pause for a rate limit (the provider asked the studio to wait) lies behind the check: a turn that passed the check may leave
  after the time is up, by at most the length of that pause. Known limit (outside reading of 12-28, finding 11).
- The time runs out and the run has no calls left: the stop says "this run has no calls left" and does not offer Resume with new
  time, because Resume could send nothing (finding 10).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A role's tool loop MUST have a time budget for the whole loop. When none is set (0), it MUST be one request's time
  (maxMillis) multiplied by the turns of the loop, made the same way as the loop's token budget.
- **FR-002**: Before each request of the loop, the time since the loop's first request in this run MUST be compared with the loop's
  time budget. At or over the budget nothing is sent.
- **FR-003**: A loop refused for time MUST end the role with the code budget.time, and MUST keep every proposal staged before the
  refusal. The role then ends as after the loop's call or token limit: in a first run it is done offline and named among the
  roles a limit stopped, with the time sentence; in a resumed run the run stops at that role and is kept.
- **FR-004**: One late answer alone MUST never stop a loop: an answer arriving after one request's time stays kept and marked late
  (MG-832), and the loop is stopped only by its whole-loop budget.
- **FR-005**: The loop's time MUST count from the first request sent in this run, measured by the loop itself (also for a loop with
  no record in the song). Turns replayed from the song's record MUST count no time, and the time the app was closed MUST not count.
- **FR-006**: A loop stopped by time MUST NOT send again by itself (reopening, restarting, or a later start). In a first run its role
  is done offline and the loop isn't asked again in that run. In a resumed run the run stops at that role and stays open in the
  song's record; only the person's Resume goes on with it, and that Resume starts a new time budget of the same size as a first
  start, worked out from the run's parameters at the Resume.
- **FR-007**: The sentence for a loop refused for time MUST say that the role's time ran out and that nothing more was sent. When a
  resumed run stops there, its status MUST name the role, say that the run is kept, and, for a paid model, say that Resume sends
  paid requests again.
- **FR-008**: A negative elapsed time MUST count as zero, and the budget computation MUST not overflow.

### Key Entities

- **Loop time budget**: the most time a role's tool loop may take in one run, from its first request; set, or one request's time
  multiplied by the loop's turns.
- **Loop start**: the moment of the first request this run sends for the loop; replayed turns don't set it.
- **Time refusal**: the loop's end with code budget.time; the proposals staged before it are kept and the loop stays open.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every test where the loop's time budget is reached, zero further requests are sent (the fake provider's count
  doesn't change after the refusal).
- **SC-002**: In every test where it is not reached, the loop sends the same turns as before this feature (no new refusal), with a
  late single answer included.
- **SC-003**: 100% of proposals staged before a time refusal are present after it.
- **SC-004**: After a time refusal in a resumed run, closing and opening the song sends zero requests; one Resume sends again.
- **SC-005**: Each behaviour requirement (FR-001..FR-006, FR-008) has a planted fault that turns its test red, among them "no check"
  and "the check against one request's time".

## Assumptions

- AC-2 of the ledger row (a role loop's store that can't be opened: code toolloop.store_unavailable, no request of that role sent)
  is not part of this feature. Research's note moves it into MG-4454 or directly after it on the same branch.
- The time budget is set by the run's parameters where they exist; this feature adds no new setting a person sees, only the check
  and the words.
- Words a person sees go to C:/GIT/MidiGenesis-tmp/closeout/words-ad7e-g12.md for the owner's yes.
- No provider is contacted by any test; the core that checks stays free of Qt.
