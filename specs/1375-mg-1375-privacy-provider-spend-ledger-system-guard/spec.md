# Feature Specification: Spend guards on tool-loop input growth, unchanged material and estimate overruns (MG-1375)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1375-mg-1375-privacy-provider-spend-ledger-system-guard`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1375 (CAP-0089; units R-IDEA-23316, R-IDEA-41628:res2, R-IDEA-30342; actor system, artifact spend ledger),
started under owner decisions 311 and 323. AC-1 "cap cumulative input growth tool loop: loop stopped past set input
multiple. Test backlog.cap_0089.ac01_cap_cumulative_input_growth_tool_loo [fail: Checking only per-turn input size]".
AC-2 "check material outside request preserved: notes outside the request verified unchanged. Test
backlog.cap_0089.ac02_check_material_outside_request_prese [fail: check compares note counts only]". AC-3 "check
preflight token estimate against reported usage: overrun frequency and size reported. Test
backlog.cap_0089.ac03_check_preflight_token_estimate_again [fail: Report that lists only the mean overrun]". The ledger
notes say "Corrected AC text pending"; this spec takes the smallest testable reading of each line and says so.

## Measured today (before this feature)

- A tool loop resends the whole conversation on every turn, so the input it is billed for grows with each turn. The loop
  limits provider calls, tool calls per turn and (MG-1954) output tokens, but nothing limits the input added up over the
  turns; each request is only checked on its own against the session caps.
- AC-2 is already met on main for changes that declare their scope: the workspace service compares every note outside
  a declared scope (tracks and a tick range) by identity and content, not by count, and refuses a change that adds,
  removes, moves or alters one with `ws.service.out_of_scope` (MG-655, test `core.r6_declared_scope`; the same check
  serves the scoped regeneration accept of MG-1059). No test carries the ledger's AC-2 name, and no check proves that a
  count-only comparison would be caught.
- The spend ledger marks each settled attempt whose reported usage exceeded its reservation (`overrun`) and the session
  usage counts them, but nothing reports how often the preflight estimate was exceeded, by how much, or the spread of
  those sizes. The recorded-run check (`core.budget_estimate_vs_recorded`) reports a count and the largest excess on one
  committed run only.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Who may set the input-growth multiple, and which values are allowed? → A: Only a person, in the role's task budget
  (role configuration) or by a caller of the tool loop; whole numbers 1..64, absent or 0 = off; any other value is
  refused when the configuration is saved (`orch.roleconfig.invalid`). Agents and roles cannot change it.
- Q: What counts as "the first turn's input" that the multiple is measured against? → A: The input of the first request
  this loop sent or replayed: reported input plus cache creation and cache read tokens, or that request's preflight
  estimate when usage was not reported.
- Q: Which ledger attempts does the overrun report compare? → A: Settled attempts that were sent and reported usage
  (completed or failed after sending, usage known). Open, uncertain, refused-before-send and unknown-usage attempts are
  counted as "not comparable"; an overrun's size is reported minus reserved tokens.
- Q: How do people read the overrun report outside the studio window? → A: A new read-only studio command
  `budget overruns` for one session label, printing JSON `mg.budget.overruns/1`; the studio window display is a GUI
  split (new id).
- Q: Does AC-2 change product code? → A: No; it is a test under the ledger's name on the existing MG-655 rule plus a
  planted count-only comparison. A change without a declared scope keeps today's behaviour.

### Session 2026-12-31 (research's sentences of 2026-12-25, and what main has today)

- Q: Where does the saved multiple reach? → A: The multiple saved for a role reaches every tool loop of that role in a real
  session: the studio (`studio role run`), the composer (the window's run) and a resumed loop. The test starts at the saved role
  configuration, not at the loop's options. [planted: the saved limit is not passed on to the loop]
- Q: What input is expected of the next request? → A: The input the previous turn reported, plus its output, plus the high
  estimate of what was added since; when the previous turn reported nothing, the high estimate of the whole request.
- Q: How is the stop told? → A: The role's record names this as the person's limit (fallback code budget), with role, sum and
  limit, and it is announced as MG-4735 says. Answers already paid for stay in the record.
- Q: What does "reserved input" mean? → A: Reserved tokens plus retained context, here and in the ledger's overrun mark; old
  rows are not rewritten and the report is computed anew from them. (The ledger's mark needs a new id; it is unchanged here.)
- Q: Which is the median of two sizes? → A: The lower one.
- Q: What if the saved role settings can't be read? → A: A limit that can't be read can't be kept: in the window no role gets a
  tool loop, each asks once, and the outcome of the run says so; `studio role run` stops before it sends. (Decision of the engineering agent, reversible.)
- Q: What does a resume do at the limit? → A: The role's stored answers are used and counted, nothing more is sent for it, and the
  role is finished by the offline engine with the reason; the run goes on. A higher multiple saved before the resume counts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A tool loop stops before its added-up input passes a set multiple (Priority: P1)

A role runs a tool loop. The person (or the role configuration) sets an input-growth multiple, for example 6: the input
of all turns added together may not pass six times the input of the first turn. Before each further turn the loop adds
the next request's input estimate to the input already sent; when the total would pass the multiple, the loop stops
before sending, says why, and nothing more is sent.

**Why this priority**: AC-1; per-turn checks let a long loop spend many times its first request without any single turn
looking large.

**Independent Test**: a scripted mock provider keeps asking for tools; every turn is smaller than twice the first, yet
the added-up input passes the multiple; the loop stops at the right turn with nothing sent after it.

**Acceptance Scenarios**:

1. **Given** a multiple of 4 and a first turn of 1,000 input tokens, **When** turns of 1,000, 1,100 and 1,200 have been
   sent (total 3,300) and the next would add about 1,200 more (total above the limit 4 x 1,000 = 4,000),
   **Then** the loop stops before sending it with `tool.input_growth_exceeded`, the provider saw exactly 3 requests,
   and the message names the total so far, the next estimate and the limit.
2. **Given** no multiple set, **When** the same loop runs, **Then** it behaves exactly as today (old route).
3. **Given** a planted guard that compares only each turn's own input with the multiple, **When** the check runs, **Then**
   it fails (the planted fault is caught).
4. **Given** a turn whose usage was not reported, **When** the total is added up, **Then** that turn counts at its
   preflight estimate, never zero.
5. **Given** a multiple saved for a role in Role settings (the field "Input limit" of MG-4017), **When** the person starts a run in the
   studio window, **Then** the role stops at that limit, its paid answers stay, and the window says which role went on offline, with which of
   its reviews, by the titles that the panel shows, and why.
6. **Given** such a run is cut off after a change was stored, **When** the song is opened again, **Then** the restored session names the same
   roles with the same reviews.
7. **Given** saved role settings that can't be read, **When** a run starts, **Then** no role uses musical tools and the outcome says so with
   the reason, also after a resume and a restart.

---

### User Story 2 - Notes outside the request are verified unchanged, by content (Priority: P1)

A change that declares what it may touch (tracks and a time range) is committed. Every note outside that scope must be
the same note with the same position, length, pitch and velocity; one moved note is enough to refuse the change, even
when the number of notes did not change.

**Why this priority**: AC-2; a count-only check lets a request silently rewrite material the person did not ask to
change.

**Independent Test**: the existing declared-scope check runs under the ledger's AC-2 name, plus a planted count-only
comparison that must miss the case of one pitch moved outside the scope.

**Acceptance Scenarios**:

1. **Given** a declared scope and a change that raises one pitch outside it (note count unchanged), **When** it is
   committed, **Then** it is refused with `ws.service.out_of_scope`, the note id is named, and nothing is stored.
2. **Given** changes that add, remove or move a note outside the scope, **When** committed, **Then** each is refused the
   same way.
3. **Given** a planted comparison that checks only note counts, **When** the check runs it on case 1, **Then** the plant
   is caught (it would have accepted the change).

---

### User Story 3 - How often and by how much the preflight estimate was exceeded (Priority: P2)

After a session, the person (or the system's own check) reads an overrun report from the spend ledger: for input and
output separately, how many settled attempts with reported usage exceeded what was reserved before sending, that count
as a share of all such attempts, and the size of every excess with its largest, median and 95th-percentile values.

**Why this priority**: AC-3; a mean alone hides a few large overruns, which are what break a cap.

**Independent Test**: a planted ledger with known reservations and reported usage gives a report whose counts,
frequencies and size statistics match values computed by hand.

**Acceptance Scenarios**:

1. **Given** 10 settled attempts with reported usage, 3 of which reported more input than reserved by 50, 200 and
   1,000 tokens, **When** the report is read, **Then** input overruns = 3, frequency = 3/10, sizes = [50, 200, 1000],
   largest 1,000, median 200, p95 1,000.
2. **Given** attempts with unknown usage, uncertain outcome or still open, **When** the report is read, **Then** they are
   counted apart as "not comparable" and never as zero overrun.
3. **Given** a planted report that gives only the mean overrun, **When** the check compares it with the hand values,
   **Then** it fails.
4. **Given** the report is read, **When** it returns, **Then** no provider was contacted and no ledger row changed.

### Edge Cases

- The program ends while a run goes on: the record is saved when an answer brought a change, so the roles that went offline after the last
  stored change aren't named after the restart. Only their mention is lost, no music and no paid answer; Resume works them out again.
- First turn with unreported usage: the multiple is measured against the first turn's preflight estimate.
- Multiple set to 1: only the first turn may be sent.
- A replayed turn from a durable loop (MG-494) counts at its recorded input, as it was paid when first sent.
- The final turn without tools (MG-1101) is checked like any other turn.
- Song kinds for AC-2: covers changes committed through the Song Workspace Service with a declared scope (scoped
  regeneration accept, selective merge, CLI or MCP commits that declare one) in project-directory workspaces. Hand
  edits in a classic `.mgproj` skipped region locks until MG-3928 and are not covered here; a change without a declared
  scope keeps the old behaviour.
- No comparable attempts: the report says so (frequency "none"), never 0 %.
- Median and p95 use the nearest-rank rule on the sizes sorted ascending (rank = ceil(p x n), p = 0.5 or 0.95), so
  small sets need no interpolation.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A tool loop MUST accept an optional input-growth multiple (off by default: byte-identical behaviour).
- **FR-002**: With a multiple set, before each send the loop MUST add the input already sent (reported input plus cache
  creation and cache read tokens, or the turn's preflight estimate when not reported) to the next request's expected input
  (what the previous turn reported as input and output plus the high estimate of what was added since, or the high estimate of
  the whole request when it reported nothing) and compare the total with the multiple times the first turn's input (the first request sent or replayed by this
  loop, reported input plus cache tokens, or its preflight estimate when not reported).
- **FR-003**: When the total would pass the limit the loop MUST stop before the journal or the provider with
  `tool.input_growth_exceeded` (limit exceeded, not retryable), naming the total so far, the next estimate and the limit;
  nothing is sent, retried or switched to another provider or key.
- **FR-004**: Role tasks MUST be able to carry the multiple from the role's task budget (a person-set whole number
  1..64; absent or 0 = off, old route); other values are refused when the configuration is saved. The saved multiple MUST reach
  every tool loop of the role: `studio role run`, the window's run and its resume. Saving another setting of the role keeps it.
- **FR-010**: When the limit stops a role in a run, its record MUST carry the fallback code `budget` and name role, sum and limit,
  and the window MUST announce the offline part with that reason (MG-4735).
  It names the role that the person set and, behind it, which of its reviews went on offline, and counts the roles, not the reviews. Roles and reviews have the titles of the panel, never their ids.
  Every record that is saved while the run goes on MUST hold the roles that went on offline until then, with their reviews. Paid answers MUST stay in the record.
- **FR-011**: When the saved role settings can't be read, no role MUST get a tool loop in the window's run, and the outcome of the run MUST
  say so with the reason.
  One failed read is enough, also when a later one works. The run's record keeps it: a resumed run, also after a restart, stays without tools and says it again.
  When only the read at a resume failed, the window says that of the part after the resume: the part before it used the tools as set.
- **FR-005**: The AC-2 guarantee MUST be checked under the ledger's test name on the existing declared-scope rule, with a
  planted count-only comparison proven to miss a content change.
- **FR-006**: The overrun report MUST give, for input and output tokens separately: comparable attempts, overrun count,
  frequency, every excess size sorted, largest, median and 95th percentile (nearest rank), and the count of attempts not
  comparable.
- **FR-007**: The report MUST be read-only and contact no provider.
- **FR-008**: The report MUST be readable outside the studio window through the read-only studio command
  `budget overruns` (JSON `mg.budget.overruns/1`). Comparable attempts are those sent with usage reported; overrun
  size is reported minus reserved tokens; for input the retained context belongs to what was reserved.
- **FR-009**: Every check uses mock or replay providers and planted ledgers only: zero outbound connections, no
  credentials read or logged, mocks never counted as real models.

### Key Entities

- **Input-growth multiple**: a positive whole number on a tool loop or role task budget; unset = off.
- **Overrun report**: per session, the input and output overrun statistics of FR-006.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the growth check the provider receives exactly the turns allowed (3 in scenario 1) and 0 after the stop.
- **SC-002**: 100 % of the out-of-scope content changes in the AC-2 cases are refused; the planted count-only comparison
  misses at least one of them.
- **SC-003**: The overrun report's counts, frequencies, largest, median and p95 equal the hand-computed values on the
  planted ledger, for input and output.
- **SC-004**: Each of the three planted faults makes its check fail. The per-turn guard and the mean-only report are kept as patches of the
  product (plants-night.md) and were not run yet: a copy of a wrong guard inside the test proves nothing about the product.
- **SC-005**: The checks contact no provider and spend 0 USD.
- **SC-006**: In the window's run and after its resume, 0 requests leave for a role once its limit is reached, and 100 % of the roles done
  offline are named with their reviews when the run ends; after a restart in the middle of a run, those until the last stored change (FR-010).
- **SC-007**: With role settings that can't be read, 0 tool loops start and the reason is said in the outcome (FR-011).

## Dependencies

- **MG-4017** is the person's way in: the field "Input limit" in Role settings saves the multiple of FR-004. Without it a person can set the
  limit only in the saved role configuration, so MG-1375 is recorded only when MG-4017 is on main (from the same gate at the earliest).
- MG-4735 (limits are announced), MG-655 (declared scope).

## Assumptions

- Agent-doable scope only: core rules, a read-only report and planted checks. Reading overruns on real paid runs is
  owner/operator-run.
- Reservation before send, no automatic resend and no silent provider or key switch are unchanged.
- The preflight estimate is the one the spend ledger reserved (the heuristic, or MG-1374's conservative bound where that
  applies); the report compares with what was reserved, whichever it was.
- The ledger notes mark the AC text as pending correction; if the corrected text differs, the change is a later id
  (cycle-time rule 8), not a reopen.
