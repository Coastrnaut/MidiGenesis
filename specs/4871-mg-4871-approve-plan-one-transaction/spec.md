# Feature Specification: Approving a paid AI plan is one step

**Feature Branch**: `feat/mg-4670-4708-lostwork` (MG-4871)

**Created**: 2026-12-25

**Status**: Draft

**Input**: Research sweep AC-3 (`MidiGenesis-tmp/research-r/SWEEP-AC/report.md`). Approving a paid AI plan writes the plan,
the session, the plan's start decision, the link to the proposal, the session's plan approval and the first tasks one
after another, each in its own write. A stop between two writes leaves half an approval behind. Approving again then starts
a second session, or it is refused as "already approved" and nothing starts the generation.

## Clarifications

### Session 2026-12-25

- Q: Is starting the generation itself part of the one approval step? → A: No. The step stores the records only, and it
  ends before the first request. The run starts after the step is stored. If the run fails to start, the plan is left
  approved with no run, which is User Story 2's case.
- Q: When does an approved plan count as "having no run"? → A: Its session has no task that has started, no stored
  attempt for any request, no recorded tool turn on any of its tasks and no resume record of the composer naming it
  (judge 2026-12-26), and the plan has no mark that its generation began (outside reading 2026-12-28). With one of them the run is resumed
  if it can be (Resume), never started again.
- Q: Why a mark of its own? → A (2026-12-28): a generation by the offline engines sends nothing and may leave no other trace. After a restart with
  an AI connected, "Start generation" would have been offered for a finished song, and it would have cost money.
- Q: Which roles does "Start generation" use after a reopen? → A: the roles of the approval (changed on 2026-12-29 by MG-3985
  FR-013 and FR-014; before, the roles that were chosen at that moment). An approval that names none is asked about. The approved plan is unchanged.
- Q: What does the command line do for an approved plan with no run? → A: Running the approval again starts the run from
  the stored plan once, instead of refusing. It never stores a second plan or session.
- Q: What about older half-stored approvals, for example a session with no link? → A: They are out of scope. They keep
  today's behaviour, and the person can ask again. Only "approved, linked, no run" gets "Start generation".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Approving a plan stores all of it or none of it (Priority: P1)

The person asked an AI for a plan (a paid request), reviewed it and presses Approve. Either the plan, its session, the
start decision, the link to the proposal, the approval and the first ready tasks are all stored, and the generation
starts, or none of them is stored. If none is stored, the person is told so and can approve again. Approving again stores
exactly one plan and one session.

**Why this priority**: the plan was paid for. A half-stored approval either duplicates a session or locks the person out
of the plan they paid for.

**Independent Test**: plant a write failure between each pair of steps in turn. After each failure, check that nothing of
the approval is stored, then approve again. In every case exactly one plan and one session exist, the generation starts,
and no request is sent.

**Acceptance Scenarios**:

1. **Given** a proposed paid plan, **When** the person approves and every write succeeds, **Then** one plan, one session,
   one start decision, one link and one approval are stored and the generation starts.
2. **Given** a proposed paid plan and a write that fails at any step of the approval, **When** the person approves,
   **Then** nothing of the approval is stored. The studio says the plan was not approved and that nothing was stored or
   sent (owner wording, draft), and the proposal can be approved again.
3. **Given** scenario 2 has happened, **When** the person approves again and the writes succeed, **Then** exactly one plan
   and one session exist for the proposal, and the generation starts once.
4. **Given** any of the above, **When** the approval runs, **Then** no request is sent to any AI provider: approval is
   local.

---

### User Story 2 - An approved plan without a run can be started (Priority: P2)

A plan was approved before this change, or approved while the program stopped before the generation began. The plan is
stored as approved, but no run exists. On reopening, the studio offers "Start generation" for that plan. It starts exactly
one run from the stored plan and records it, and it sends nothing more than that run itself would send.

**Why this priority**: older records and an interrupted start must not leave a paid plan without a way on.

**Independent Test**: store an approved plan with its session but no run, reopen the song, press "Start generation" once
and then again. Exactly one run exists; the second press is refused because a run is going.

**Acceptance Scenarios**:

1. **Given** an approved plan with no run, **When** the song is opened, **Then** "Start generation" is offered (owner
   wording, draft), "Approve" is not offered again, and the plan card names the plan.
2. **Given** that offer, **When** the person presses it, **Then** exactly one run starts from the stored plan and is
   recorded, and the offer disappears.
3. **Given** a run already exists for the plan, **When** the song is opened, **Then** "Start generation" is not offered.
4. **Given** a plan whose generation ran to its end without an AI (offline engines), **When** the song is reopened with an AI connected,
   **Then** "Start generation" is not offered, the page says that this plan's generation has already run, and nothing is sent.
   Test: `TestAiSongFlow::finishedOfflineRunIsNotOffered`.
5. **Given** a run that was interrupted and can't be resumed, **When** the person looks for a way on, **Then** the page says that the generation was
   started but did not finish, why it can't be resumed if that is known, and how to generate again from the plan's text. It never says "resume it".
   Test: `TestAiSongFlow::runWithoutResumeNamesTheWay`.
6. **Given** a song of an earlier version whose plan was generated and whose only trace is the composer's record of that run, **When** it is opened
   with an AI connected, **Then** "Start generation" is not offered and nothing is sent. Test: `TestAiSongFlow::olderRunIsNotOfferedAgain`.
7. **Given** a song that holds neither the mark nor such a record, and either its plan was approved by an earlier version, which did not note every
   run (ruling 502), or it holds changes that a composer session stored after the approval, **When** it is
   opened, **Then** the page says that the song does not say whether the generation has run. "Start generation" asks once more before a run with a
   model, with No as the default; No starts and sends nothing. A run without a model is not asked about. While the composer's session with
   those changes is still listed, the page is at step 5 instead: it shows the changes, offers no start and claims nothing about the run. Test:
   `TestAiSongFlow::unclearRunIsAskedOnce`, `TestAiSongFlow::olderPlanWithoutATraceIsAskedAbout`.

### Edge Cases

- The song folder is read-only: the approval and "Start generation" are refused before anything is written, with the
  read-only reason.
- The program is ended after the approval is stored but before the generation starts: on reopening, "Start generation" is
  offered (User Story 2).
- The program is ended during the approval write: on reopening the proposal is still unapproved (nothing of it stored),
  and Approve is offered.
- The command line's plan approval (`studio song` approve path) uses the same single step, so a rerun after a failure
  stores one plan and one session.
- The proposal was edited before approval: the edited plan is what is stored, as now.
- A plan-value choice (MG-674 decisions) is part of the same step.
- The generation ran offline to its end, and the song is reopened with an AI connected: not offered again (User Story 2, scenario 4).
- The run was interrupted and its resume record is unusable: the refusal names what can be done (User Story 2, scenario 5).
- A song generated from its approved plan before this version has no `plan.llm.run`. The composer's record of
  the run, which names the session, counts as a run in any state. A song that has neither is offered Start generation, and scenario 7 asks first.
- An earlier version left no such record for a run without a model, and such a run may have stored no change. So from this version on the approval
  itself says that runs are noted for this plan. Only a plan with that word, and without any trace of a run, is said to have "not started".
- A start that was refused because the song could not store it leaves a composer's record that names the session, marked as never run. It is no run:
  "Start generation" stays offered, also after a restart. Test: `TestAiSongFlow::refusedStartOfAPaidRunIsOffered`. A refused start of an earlier
  version has no such mark and counts as a run; nothing can cost then.
- The mark that the generation began can't be stored at the start (the song isn't saving): it is tried again when the run ends. If that fails too,
  the window says so and says what follows, and the studio tries again when the person chooses File > Compose with AI. Test:
  `TestAiSongFlow::runThatCouldNotBeNotedIsTold`.
- The command line stores the mark before it makes the song. So a stop in between never leaves a made song that "has not started". The same command
  with --resume goes on after such a stop, also when the song was already made and only the flow's own record was missing: it takes that song.
  Test: song_flow_check, a failure at each write of the command.
- The command line made the song and can't store the mark: the command succeeds, its output says that the song is made and that only this note is
  missing, and the same command with --resume stores it. It makes nothing again and asks no provider. Test: song_flow_check, the same failures.
- The command line made the song from the approved plan: the studio doesn't offer "Start generation" either.
- "Start generation" is pressed when a run has meanwhile started (for example from the command line): it is refused,
  with the reason, and nothing is sent (owner wording, draft).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Approving a proposed plan MUST store the plan, its session, the plan's start decision, the link to the
  proposal, the session's plan approval and the first ready tasks in one store transaction. If any of them fails, none is
  stored.
- **FR-002**: When the approval is not stored, the person MUST be told that the plan was not approved and that nothing
  was stored or sent (owner wording, draft). The proposal MUST stay approvable.
- **FR-003**: After a failed approval, approving the same proposal again MUST store exactly one plan and one session for
  it. No second session may exist for one proposal.
- **FR-004**: The approval and "Start generation" MUST send no request to any AI provider. The generation's own requests
  follow the existing consent, budget and send rules.
- **FR-005**: For a plan that is stored as approved and has no run, the studio MUST offer "Start generation" (owner
  wording, draft). It starts exactly one run from the stored plan, records it, and is then no longer offered.
- **FR-006**: "Start generation" and the approval MUST be refused on a read-only song folder before anything is written,
  naming the read-only folder.
- **FR-007**: The command line's plan approval MUST use the same single step (FR-001, FR-003). For an approved plan with
  no run, approving again on the command line MUST start that run once instead of refusing.
- **FR-009**: The approval step MUST end before the run's first request. A run that fails to start leaves the plan
  approved with no run (FR-005). "No run" means that none of these five marks exists: a task that has started, a stored attempt for a request, a recorded tool turn,
  a composer's record of a run that names the session (in any state; the record of a refused start is no run), and the mark "this plan's generation has begun". That last mark MUST be stored once for every
  generation, also for one by the offline engines, in the studio and on the command line. If one of the marks exists, "Start generation" is not
  offered. Pressed all the same, it starts and sends nothing, and says what can be done: Resume, if the run can be resumed; otherwise how to
  generate again from the plan's text (texts in the contract, owner wording, drafts). Planted-fault test: a generation that leaves no mark
  turns `finishedOfflineRunIsNotOffered` red.
- **FR-010** (second outside reading 2026-12-28): Where none of the marks exists, but the plan was approved by an earlier version, or the song
  holds changes that a composer session stored after the approval, or its records can't be read, the page MUST NOT claim that the generation has not started. It says what is known, and "Start
  generation" MUST ask once more, with No as the default, before a run with a model starts. Where the mark can't be stored, the person MUST be told,
  in the window and on the command line. Tests: scenarios 6 and 7 and the edge cases above.
- **FR-008**: A planted write failure between each pair of approval steps MUST be covered by a test showing FR-001 and
  FR-003 (nothing stored, then exactly one of each after approving again).

### Key Entities

- **Plan proposal**: the AI's proposed plan for a brief, stored before review. It is approvable until it is linked to an
  approved plan.
- **Approved plan**: the reviewed plan, saved, with its start decision.
- **Session**: the AI song session started from the approved plan, with its plan approval and first ready tasks.
- **Link**: the record that ties the proposal to the approved plan and its session ("adopted").
- **Run**: the generation of a session; a plan with a session but no run is the case "Start generation" serves.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested approvals with a planted failure at each step, nothing of the approval is stored, and
  approving again yields exactly one plan and one session.
- **SC-002**: 0 provider requests are sent by the approval and by "Start generation" themselves in every tested case.
- **SC-003**: 100% of tested approved plans without a run offer "Start generation" on reopening, and pressing it twice
  yields exactly one run.
- **SC-004**: The person-visible outcome of every tested failed approval says that nothing was stored or sent.

## Assumptions

- The store supports writing several records in one transaction (as approving a candidate already
  does). The approval's steps can run inside one such transaction.
- "Start generation" sits where the plan card shows an approved plan in the AI song page. The command line offers the same
  through a repeated approval (FR-007).
- Older half-stored approvals, for example a session without a link, keep today's behaviour and are out of scope.
- MG-4802 (Compose plan stored, worktree w-4802) changes the same planner. This feature keeps its change to the approval
  step and its studio and command-line callers, and is joined after MG-4802 if both are ready.
- Person-visible sentences are owner wording drafts, listed in the commit.
- No ledger write: the lead binds MG-4871 at join.
