# Feature Specification: MG-558 Crash before dispatch

**Feature Branch**: `worktree-agent-a1f399a845d2cfd9a` (spec directory `558-mg-558-crash-before-dispatch`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-558 Crash before dispatch: Kill process after intent commit and before send. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Task classified safely; no automatic network on restart. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 "Commit protocol and recovery" item 1 (brief, assignment, base revision,
attempt and budget reservation committed and the dispatch intent marked durably before a request; a crash around
dispatch is conservatively uncertain) and item 4 (resume from the committed boundary, no automatic network on reopen);
section 6 (on reopen show pending tasks and a Resume action, do not send automatically; explicit retry authorization, no
hidden duplicate charges). This feature belongs to the usability and fault-injection phase (MG-552..MG-571): it does not
add a new saving mechanism, it attacks the existing ones (request journal MG-340/341, provider budget ledger MG-485,
provider factory MG-482, startup recovery MG-346, resume routing MG-494) with real process kills at exact points.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: Which budget figure must stay unchanged across the crash? → A: The single accounted total of the request session
  (journal attempts plus the linked provider budget ledger attempt, each charged once), read before the kill by the child
  and after reopening by the test.
- Q: Which recovery runs on reopen? → A: Exactly what the studio's startup runs: the read-only scan, then the default
  Recover (request journal recovery and the session restart rule). Ledger reservations left open stay open and counted;
  no other recovery is invoked.
- Q: What counts as a transport attempt? → A: Every call that reaches the scripted adapter at the bottom of the provider
  factory chain; it appends one line to the attempt log before answering. The process-wide transport counters of the
  guarded HTTP transport are checked as well.
- Q: Where exactly is K3? → A: Inside the scripted adapter, after every chain layer above it ran (consent, privacy,
  budget, persistent budget dispatch mark) and before the attempt line is written.
- Q: How are locks shown intact? → A: The seeded song carries a locked track and a locked note; the reopened lock summary
  and the locked material must equal the acknowledged ones.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A request that was prepared but never sent is not lost and not sent behind my back (Priority: P1)

The musician asked a role (for example the bass specialist through the Claude-like provider) to work on the song. The
program recorded the request (what will be asked, of which role, against which version, with how much budget reserved)
and then died before anything left the computer. When the musician opens the song again, the song is exactly as it was,
the prepared request is listed as "never sent, nothing charged" with the choices Send or Abandon, and nothing is sent
until the musician presses Send.

**Why this priority**: A crash at this point must neither lose the request nor turn it into an unauthorized (and
possibly billable) request on the next start.

**Independent Test**: A separate program prepares the request on a real song file and is killed at the exact point
"intent committed, dispatch not marked"; the song is reopened through the studio's own startup and inspected; every
transport attempt is counted by a scripted stand-in provider that writes one line per attempt.

**Acceptance Scenarios**:

1. **Given** a process killed right after the request intent was committed, **When** the song is reopened by the studio,
   **Then** the version, history, locks, sessions and tasks equal what the process had acknowledged, the request is
   listed as never sent with the choices send and abandon, and the transport attempt count is 0.
2. **Given** that reopened song, **When** the musician chooses Send, **Then** exactly one transport attempt is made and
   the budget is charged once.

---

### User Story 2 - A request whose dispatch was being marked is treated as uncertain (Priority: P1)

The program had already marked the request as being sent (or had entered the provider pipeline) but died before the
stand-in transport was reached. The program cannot prove that nothing left the computer, so after reopening the request
is shown as "sent, outcome unknown, may have been charged", with Retry (which requires acknowledging a possible
duplicate charge) or Abandon. The reservation stays counted; nothing is refunded by assumption and nothing is resent.

**Why this priority**: This is the conservative classification required by the commit protocol.

**Independent Test**: Kill at "dispatch mark committed, permit not used" and at "inside the provider pipeline, before
the transport"; reopen; check classification, budget and transport count.

**Acceptance Scenarios**:

1. **Given** a kill after the dispatch mark committed, **When** the song is reopened, **Then** the request is uncertain
   with choices retry and abandon, its explanation says it may already have been charged, the budget counted before the
   kill is unchanged and the transport attempt count is 0.
2. **Given** that request, **When** the musician retries without acknowledging the possible duplicate charge, **Then**
   the retry is refused and nothing is sent; **When** the musician acknowledges, **Then** exactly one new attempt is
   sent.

---

### User Story 3 - The tests would notice a broken recovery (Priority: P2)

Each crash check has a sensitivity check that applies a realistic defect (an automatic resend on startup, a lost
request, a duplicated version, a changed lock) and shows that the same oracle reports it.

**Independent Test**: Run the oracle against deliberately damaged outcomes; each must be reported as a violation.

### Edge Cases

- The process dies before the intent commit: nothing about the request exists; the song is unchanged (covered by the
  existing MG-339/340 tests, referenced, not repeated).
- Reopening twice: the second reopen changes nothing and still sends nothing.
- The workspace is opened read-only by a second instance: no recovery marks are written and nothing is sent.
- The kill happens while another program instance is idle: out of scope (one writer per song, MG-325).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST kill a real child process (process termination, no clean-up code) at each named point:
  K1 `after-intent` (request intent and budget reservation committed; dispatch not marked), K2 `after-dispatch-mark`
  (dispatch mark committed; nothing passed to the provider pipeline), K3 `in-pipeline-before-transport` (the provider
  pipeline was entered and its own budget dispatch mark committed; the transport was not reached).
- **FR-002**: Each kill MUST happen only after the child reported what it had acknowledged at that point (canonical song
  state, sessions, tasks, attempts, budget, locks) against a real song file.
- **FR-003**: After each kill the reopened song's canonical state (heads, revision token, history depth, locks,
  sessions, task and attempt records, proposals, decisions, candidates) MUST equal the acknowledged state before any
  recovery runs (no acknowledged work lost, no version duplicated).
- **FR-004**: Reopening MUST use the studio's own startup path (scan, then the default Recover) and MUST make zero
  transport attempts, measured by the scripted transport's attempt log and by the process-wide transport counters.
- **FR-005**: After reopening, K1 MUST be classified never sent (choices send, abandon; "nothing was charged") and K2/K3
  MUST be classified uncertain (choices retry, abandon; "may already have been charged"); the resume overview MUST list
  the same item for the person.
- **FR-006**: The amount counted against the session budget after reopening MUST equal the amount the child had counted
  before the kill (no refund assumed, no extra charge).
- **FR-007**: A person's explicit Send (K1) or acknowledged Retry (K2/K3) MUST produce exactly one transport attempt; a
  billable retry without acknowledgement MUST be refused with zero attempts; agents MUST NOT be able to decide.
- **FR-008**: Each crash check MUST have a sensitivity check showing that its oracle reports an automatic resend, a lost
  request record, a duplicated version and a changed lock.
- **FR-009**: Everything MUST run offline: every provider is a scripted, labelled mock installed through the provider
  factory's adapter seam; no real provider is contacted.
- **FR-010**: Evidence MUST label the kills as process-kill simulations; a hardware power cut is not simulated and stays
  owner-pending under MG-351.
- **FR-011**: Evidence logs and child output MUST NOT contain prompt text, credentials or personal paths; the consent
  settings live in the temporary song folder, never in the user's settings.
- **FR-013** (added during implementation, finding F1): a request still marked dispatched, whose task is still running, when a song is opened MUST make
  the startup scan report the song as needing recovery (dirty, with a plain reason), also when the song was written
  without studio checkpoints (CLI, MCP or agent writers); the default Recover then makes it an uncertain request for the
  person. Before this fix such a request stayed "in flight", was not listed for the person and was not marked uncertain
  until a later studio session happened to run Recover.
- **FR-012**: For K1 the test MUST report both views truthfully: the journal says "never sent" while the provider budget
  ledger keeps the open reservation counted until the person sends or abandons (conservative charge, MG-485); the
  accounted figure therefore stays unchanged and is not presented as a refund.

### Non-goals

- New saving, journal or recovery behaviour (this feature tests the existing ones; a defect found is fixed in its owning
  feature's code with a regression test).
- Real Claude or Qwen requests, network transport, power-cut or drive-cache validation, human usability evidence.
- Crashes after the transport was reached (MG-559), after candidate commit (MG-560), during approval (MG-561) and during
  manual edits (MG-562).

### Key Entities

- **Kill point**: a named, exact moment in the request preparation where the child is terminated.
- **Acknowledged state**: what the child had durably committed and reported before the kill.
- **Transport attempt log**: one line per attempt of the scripted transport; the oracle for "nothing was sent".
- **Crash oracle**: the comparison of acknowledged and reopened state plus the classification and budget rules.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 kill points: reopened canonical state equal to the acknowledged one (0 lost, 0 duplicated).
- **SC-002**: 0 transport attempts caused by reopening, at all 3 kill points.
- **SC-003**: 3 of 3 kill points classified as specified (1 never sent, 2 uncertain) with unchanged counted budget.
- **SC-004**: Explicit person decisions produce exactly 1 attempt each; refused decisions produce 0.
- **SC-005**: 4 of 4 sensitivity defects are reported by the oracle.

## Assumptions

- Process termination stands for a crash; it is not a power cut (MG-351 reports that separately and owner-pending).
- The Claude-like profile is a scripted mock behind the real provider factory chain (consent, privacy, budget, audit,
  persistent budget, failover layers); its prices are test values.
- The predecessor MG-557 is not yet recorded; this feature touches disjoint files (divergence noted for the lead).
