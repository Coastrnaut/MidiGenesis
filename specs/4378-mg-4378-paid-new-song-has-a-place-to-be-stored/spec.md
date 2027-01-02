# Feature Specification: A paid AI answer has a place in a song that already holds AI notes

**Feature Branch**: `spec/next-answers` (specification only; the build gets its own branch)

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4378: "Write in the brief part starts its draft from the main line and puts the new song there; when the song already holds an AI chart, the
protection of AI notes refuses (ws.service.ai_notes_protected). The person sees the paid song but cannot use it." Acceptance: the paid new song is stored as
a draft of its own, or the person is told before the send that it cannot be; the protection is not weakened; the paid answer is never lost.

## Background

The owner's rule of 2026-12-13 (MG-3573) says that notes an AI wrote in an MG Chart are never overwritten by an engine, an agent or a script unless the
person accepts the change as a proposal. The program refuses such a change with the words "propose it for the person to accept". But the proposals
themselves are drafts that a role of the AI writes, and the rule refuses them too. So the way that the message names is shut.

**Write in the brief part** is one such place. It is being repaired by **MG-4447** and is not specified here. Reading the program (not reproduced) shows
that the same refusal waits, after the payment, at these other places:

| Place | What happens today in a song that holds an AI chart |
|---|---|
| Song from a plan by the roles (AI song flow, step 4) and a session of "Compose with AI" | The plan is paid for. The first role that changes an AI note is asked and paid for, its answer can't be stored, and the run ends (`composer_session.cpp:1250`, `:1123`). |
| Regenerate and Revise on a selection, with a model | The answer is paid for, can't be stored, and is gone when nothing else was kept (`contextual_actions.cpp:819`). |
| Vary with a model | The same, and the alternative stays marked "interrupted", so Continue offers to ask and pay again (`variant_jobs.cpp:676`). |
| `studio song create` | The plan is asked for and booked, then the song can never be made in this song, also not with `--resume` (`studio_song.cpp:967`). The offline planner meets the same refusal. |

The first three store through one common step (`workbench_bridge.cpp:59`). Until MG-4443 is in, Regenerate, Vary and Revise don't reach a connected model at
all; after it, this fault costs money there.

## Words

- **AI notes**: notes of a song made from an MG Chart whose writer is recorded (MG-3573).
- **AI step**: something the person starts in the studio that asks an AI for notes: the roles of a plan, a composer session, Regenerate, Vary, Revise.
- **Proposal**: one answer of an AI step, waiting for Approve or Reject. It is kept on a draft line of its own.
- **Main line**: the song itself. It changes only when the person approves or applies.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the careful default (lead's standing rule); all are reversible.

- Q: What does this feature leave to MG-4447? → A: Write of the brief part, its draft line and its check before the send. This feature uses the same kind of
  mark and the same narrow exception, and adds no second one.
- Q: Is every draft line free from the rule now? → A: No. Only the first version of a line that the studio makes for one answer of an AI step the person
  started, stored in the same step as the line. Every later change of that line by an engine, an agent or a script is refused as today.
- Q: Do agents outside the studio (the MCP server) and commands of the command line get the exception? → A: No, they are refused as today. The studio pays
  for none of the MCP answers, and MG-4447 gives lines made by an agent or a script no mark either. Decided by the lead on 2026-12-23: they don't get it.
- Q: What does `studio song create` do in such a song? → A: It is refused before anything is asked, booked or saved, and names the ways on. It is a command,
  not a step in the studio, so it gets no exception. Confirmed by the lead on 2026-12-23.
- Q: Is **Apply MGL plan** in the plan editor the person's acceptance? → A: Yes, decided by the lead on 2026-12-23. The person presses Apply on a plan that they have in front of them. The new version
  keeps the mark that the notes come from an AI. The same plan applied by a command, a script or an agent is refused as today.
- Q: What about a plan that `song create` already bought in such a song? → A: It stays in the song, and the person can write it to a file and use it in
  another song without paying again.
- Q: Does Approve change? → A: No. Approving is the person's acceptance that the rule asks for, and it works today.
- Q: Which answers does the song still refuse? → A: All that it refuses for another reason, and those of a step that no person started. The answer is then kept as
  the other refused answers are (MG-4131), and it is said in words. A full disk is no refusal: that stays with MG-4400.
- Q: Does a dry run of `song create` say it too? → A: Yes. A dry run answers whether the call would work, so it ends with the same refusal.
- Q: What does `song create` do in such a song when it asks no provider and stops before generate? → A: It works as today: it is free and shows a plan.
- Q: What happens to an alternative of Vary that was left "interrupted" by this fault before the repair? → A: It stays as it is. Continue asks the person first that
  it may have been charged, as today; nothing is asked by itself.

### Session 2026-12-31 (taken over onto today's main, group U4)

- Q: Answers that could not be stored are kept in the window and stored by a later try (MG-4448, newer than this spec). Whose are they? → A: The same step's: a later
  try stores them as proposals of the person's action. When the song itself refuses one at that try, it is kept as a refused answer (FR-006) and not tried for ever. Nothing is sent again.
- Q: A run record without a usable ID (older records)? → A: Its proposals are stored as before this change, without a step. In a song without AI notes nothing changes for it.
- Q: `--plan-out` with `--until review` now writes a file. Which checks come before the request? → A: Those of MG-4834: the place of the file is probed before anything is stored or asked.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The roles can write a song over an AI song, as proposals (Priority: P1)

A person opens a song that the AI made as a chart, writes a brief, lets the AI plan a song, and chooses Approve plan and generate. Each role's answer waits
in the Session tab with Approve and Reject, as in any other song. The song itself stays as it is until the person approves.

**Why this priority**: the plan and at least one more answer are paid for on every try, and the song can never be made.

**Independent Test**: a song folder with an imported chart that names its writer, a stand-in AI that answers the plan and the roles; press Approve plan
and generate; count the requests, read the Session tab, compare the main line, then approve.

**Acceptance Scenarios**:

1. **Given** a song that holds AI notes and a plan by a model, **When** the person chooses Approve plan and generate, **Then** every role is asked once, each
   answer waits as a proposal, and the main line is the same byte for byte.
2. **Given** these proposals, **When** the person approves one, **Then** the song takes it as one new version of the person's, and Undo gives the AI chart back.
3. **Given** these proposals, **When** the person rejects one, **Then** the main line stays the same and the draft stays in the song as today.
4. **Given** these proposals, **When** the person closes the song and opens it again, **Then** the proposals are there and nothing is asked again.
5. **Given** a session of "Compose with AI" without a plan in the same song, **When** a role changes AI notes, **Then** scenarios 1 to 4 hold too.

---

### User Story 2 - Regenerate, Vary and Revise work on AI notes (Priority: P1)

The person marks bars of an AI song and asks a model for other notes there. The answer waits in Approvals.

**Why this priority**: with MG-4443 these actions reach a paid model, and an AI song is the song they are most used on.

**Independent Test**: the same song, a stand-in for the model, each of the three actions; count the requests and read Approvals.

**Acceptance Scenarios**:

1. **Given** marked bars that hold AI notes, **When** the person uses Regenerate or Revise with a model, **Then** one request is made and its answer waits in
   Approvals.
2. **Given** the same bars, **When** the person asks Vary for three alternatives, **Then** three requests are made, three alternatives wait, and none is shown
   as interrupted.
3. **Given** the offline engine in place of a model, **When** each action runs, **Then** its result waits in Approvals too.
4. **Given** an answer that the song still refuses (for example, a program and not the person started the action), **When** it arrives, **Then** the action
   says why, the answer is kept as other refused answers are, it counts as answered, and nothing offers to ask for it again by itself.

---

### User Story 3 - The command says it before it costs anything (Priority: P1)

A person runs `studio song create` with an AI provider in a song that holds AI notes. The command refuses at once, says that this song's AI notes stand in the way,
and names what they can do.

**Why this priority**: the plan is booked today although the song can never be made.

**Independent Test**: a project file with an imported chart; run the command with a stand-in provider and without one; read the exit code, the message, the
calls and the budget, and list the branches.

**Acceptance Scenarios**:

1. **Given** a song that holds AI notes, **When** song create would ask a provider, **Then** it ends with exit code 7 and `ws.service.ai_notes_protected`, 0 requests are
   made, 0 budget attempts are booked, no draft branch is made, and the message says how to go on.
2. **Given** the same song and no provider, **When** the call would reach generate, **Then** the same refusal comes before anything is saved.
3. **Given** a flow of this brief whose plan was paid for before this feature, **When** the person runs it with `--until review --plan-out FILE --resume`, **Then**
   the plan is written to the file and nothing is asked.
4. **Given** a song without AI notes, or `--branch` with a line without AI notes, **When** song create runs, **Then** it works as today.

---

### User Story 4 - The owner's rule holds everywhere else (Priority: P1)

**Why this priority**: the owner's rule must not be weakened by this repair.

**Independent Test**: in a song that holds AI notes, let an agent write over them on the main line, on a draft the person made, on a proposal's line after its first
version, through the MCP server, and as a command.

**Acceptance Scenarios**:

1. **Given** a song that holds AI notes, **When** an engine, an agent or a script changes them on the main line, **Then** it is refused as today and nothing is stored.
2. **Given** a proposal's own line, **When** an agent changes it a second time over AI notes, **Then** it is refused as today.
3. **Given** a draft line that the person, an agent or a script made in another way, **When** an agent writes over AI notes there and claims an AI step, **Then** it
   is refused as today.
4. **Given** the MCP server or a command of the command line, **When** it proposes a change over AI notes, **Then** it is refused as today, and no line is left behind.

### User Story 5 - The person's own Apply counts (Priority: P2)

A person changes the plan of an AI song in the plan editor and presses **Apply MGL plan**. The song takes it as one new version. It still says that an AI wrote its notes.

**Why this priority**: nothing is paid or lost today, but the button of the person is refused with advice that doesn't help ("preview again, then apply").

**Independent Test**: in a song that holds AI notes: a plan in the editor, Preview, Apply; read the version, its author and the mark; Undo; then the same plan by a command.

**Acceptance Scenarios**:

1. **Given** a song that holds AI notes, **When** the person presses Apply MGL plan, **Then** the song has one new version of the person's, and the mark that its notes come from an AI, with the writer's name, is kept.
2. **Given** this version, **When** the person presses Undo, **Then** the AI's notes are back byte for byte.
3. **Given** a lock on an AI note, **When** the person presses Apply, **Then** it is refused because of the lock, as in any song.
4. **Given** the same plan, **When** a command, a script or an agent applies it, **Then** it is refused as today.

### Edge Cases

- A role only adds a track and leaves the AI notes as they are: it was never refused, and nothing changes.
- The song changes, or a lock is added, while an AI step runs: the proposal is stored for the version it was made for, and Approve treats it as outdated, as today.
- An empty draft line that an older program left behind has the name of the new proposal: it has no mark, so a new line is made and the old one stays.
- A dry run of song create in a song that holds AI notes: the same refusal; nothing is asked or booked anyway.
- song create with `--until plan` and no provider: works as today and changes no note.
- The song is open read-only: as today, nothing is asked where the step has to be recorded first.
- The song is not in a folder: the rule applies to song folders only; the answers stay in the window as today (MG-4399).
- Two proposals of one step: each has its own line, so the second never writes over the first.
- The proposal's own notes: after Approve the song holds what the person approved. Whether the approved notes are AI notes again follows MG-3573 and is not changed.
- A program from before this feature opens the song: the mark is an entry that it doesn't read, and it shows the draft line as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An answer of an AI step the person started in the studio MUST be stored as a proposal on a draft line of its own, also when it changes, moves or
  removes AI notes. Line and answer MUST be stored together or not at all (MG-4109).
- **FR-002**: The exception MUST hold only for that first version, on a line that carries the mark of the person's AI step, made in the same storing step. The
  mark MUST NOT be given by an agent, a script or a command, and MUST NOT be added to a line that exists. It MUST be the kind of mark that MG-4447 brings; there is
  one exception from the rule in the program, not two.
- **FR-003**: Every other change that alters AI notes MUST be refused as today (MG-3573 FR-009, FR-010, FR-010a). Every other check (locks, an outdated base,
  read-only, an agent on the main line, private marks) MUST apply to proposals unchanged.
- **FR-004**: The main line MUST NOT change until the person approves. Approve, Reject and Undo MUST work as today.
- **FR-005**: FR-001 MUST hold for the roles of a plan, for a composer session, and for Regenerate, Vary and Revise, with Claude, with a local model and offline.
- **FR-006**: An answer that the store refuses all the same MUST be kept as a refused answer is kept today (MG-4131), with the reason in words, MUST count as answered and
  as paid, and MUST NOT leave a state in which it is asked for again by itself or offered as "interrupted".
  When the song refuses one answer of several alternatives, the remaining ones MUST NOT be requested, because the song would refuse them too. The answers that
  already came are kept, and the person is told how many alternatives weren't requested and why.
- **FR-007**: `studio song create` MUST check, before it asks, books or saves anything, whether the line it starts from holds AI notes. If it does, a call
  that would ask a provider (a dry run included) or would reach generate MUST end with exit code 7 and `ws.service.ai_notes_protected`, with 0 requests, 0 booked attempts and no new branch.
- **FR-008**: The message of FR-007 MUST say in plain words that the song holds notes an AI wrote, that nothing was sent or booked, and the ways on: a new
  song folder, `--branch` with a line without AI notes, or the studio's AI song flow, where each change waits for approval. When the flow already holds a plan by a
  model, it MUST also say that the plan is kept and how to write it to a file.
- **FR-009**: `studio song create --until review --plan-out FILE` MUST write the plan to the file, as its help text already says ("write the generation plan MGL
  after review"); with `--resume` it MUST work in a song that holds AI notes, and ask nothing.
- **FR-010**: No path of this feature MUST send a request a second time, or switch to another provider or offline without saying so. The texts that are sent MUST
  NOT change.
- **FR-011**: The AI guide MUST say that AI steps work in a song that the AI made and that the AI's notes stay until Approve. The command line's page MUST say when
  song create refuses, and the ways on.
- **FR-012**: **Apply MGL plan** by the person in the studio MUST count as the person's acceptance of the change to AI notes. The version MUST be the person's, MUST keep the mark that the notes come from an AI
  together with the writer's name, and MUST be protected afterwards as before. A plan applied by a command, a script or an agent MUST be refused as today. Loading a plan file as the song stays as today.

### Which test shows each requirement as broken

Each planted fault is one change in the program that must turn exactly the named check red. The checks go the person's way (the window or the command).

| Requirement | Check | Planted fault |
|---|---|---|
| FR-001, FR-005 | roles of a plan, a session, Regenerate, Vary, Revise: each answer waits as a proposal | today's store without the mark, once for the session and once for the actions |
| FR-002 | a second change of the proposal's line by an agent is refused | the exception holds for the whole line |
| FR-002 | a line made by an agent or a command that claims a step is refused | the mark is taken from the name of the line |
| FR-003 | an agent's change on the main line, through MCP and by a command is refused | the rule is off for agents |
| FR-004 | the main line is the same byte for byte before Approve | the proposal is stored on the main line |
| FR-006 | a refusal by the song in Vary leaves no "interrupted" alternative; its answer is listed with the reason | today's early return |
| FR-006 | the song refuses the 2nd of 4 alternatives: 2 requests, both answers kept, "2 more alternatives were not requested" | the refusal counts as a good answer and the next one is requested |
| FR-007 | song create: 0 requests, 0 attempts, no branch | the check comes after the plan |
| FR-009 | `--until review --plan-out` writes the file | today's return before the file is written |
| FR-010 | requests counted in every check above | a second request after a refusal |
| FR-012 | Apply MGL plan by its button stores one version, and the mark with the writer's name is there | today's refusal |
| FR-012 | after Apply an agent's change is still refused | the mark is dropped at Apply |
| FR-012 | the same plan by a command is refused | the acceptance is taken from the kind of change and not from the person's press |

### Key Entities

- **Mark of an AI step**: says which of the person's AI steps made a draft line. It is written with the line, never later, and holds no text of the song or the request.
- **Proposal line**: a draft line with that mark and one answer as its first version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a song that holds AI notes, 5 of 5 AI steps (roles of a plan, session, Regenerate, Vary, Revise) end with their answers waiting for approval.
  Before: 0 of 5 when an AI note changes.
- **SC-002**: 0 paid answers are lost and 0 requests are made twice in all scenarios.
- **SC-003**: The song is the same byte for byte before and after each AI step, until Approve.
- **SC-004**: song create in such a song makes 0 requests and books 0 attempts. Before: 1 or more of each.
- **SC-005**: Every case of User Story 4 is refused, with 0 versions and 0 lines stored.

## Assumptions

- **Order**: after MG-4447 (the mark and the exception) and MG-4443 (the actions reach the model). If MG-4447 changes its mark, this feature follows it.
- **Neighbours, not built here**: MG-4447 (Write of the brief part), MG-4443 (sending from the action window), MG-4400 (an answer that can't be stored doesn't hide
  the ones before it), MG-4260 and MG-3939 (one rule for AI answers in the panel), MG-4416 (a stored plan can be taken up with `--resume`; same command, other step),
  MG-4441 (closing).
- The other writers of proposals keep today's behaviour; see Limits.
- MG-3573 names a compiled plan as a refused change. FR-012 makes the person's own Apply an acceptance; MG-3573 gets an amendment at the build, and its spec isn't edited.
- Tests use stand-ins; no AI provider is called.

## Limits

These ways still meet the protection as before: a change to an AI's notes is refused there. Read in the code on 2026-12-31, not run. In the product **no paid answer is lost** by this today,
because none of the ways that would drop one is reached by an AI provider.

| Way | What happens in a song with AI notes | Is an answer lost? |
|---|---|---|
| Tools for an assistant (MCP) that change a line or store a candidate | refused, nothing is stored | No. The assistant gets the reason, and its text stays in its own conversation |
| Inline correction | refused, the request for it stays in the song | No. The program's own algorithms make the correction |
| Taking over a part of a proposal (selective acceptance) as a proposal of an AI | refused; no window or command calls it. The person's own acceptance passes | No. The proposal it comes from is stored already |
| Collaborative and autonomous mode, moving a stored proposal to the draft | held, with the reason | No. The proposal stays stored |
| Automatic loop, critique loop, `auto revise`, a part or motif from the command line, compose from the command line or MCP | refused | No. They work offline or with the test provider |
| Revision request sent to a provider | refused by the store, and nothing is recorded: the request shows as sent with an unknown outcome | **It would be.** Not reached today: the window has no provider set up for it (`setSender` is called nowhere), and it says so before anything is saved |
| Launching a task on its assigned provider (`launchAssignedTask`) | refused, the task fails | **It would be.** Not reached today: no window or command calls it |
| Parallel roles and a full song with a provider | refused; the finished parts are counted as not kept | **They would be.** Not reached today: the commands and tools use the offline variant only; the test tool works in a new song of its own |

Whoever connects a provider to one of the last three MUST first give it the person's step (`CandidateStoreOptions::step`) and keep a refused answer as FR-006 does.
