# Feature Specification: MG-461 Provider handoff UI

**Feature Branch**: `worktree-agent-a7f7444ad5f4fe8bf` (spec directory `461-mg-461-provider-handoff-ui`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-461 Provider handoff UI: Switch provider for unfinished role/task with context preview.
Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and
acceptance: No resending completed tasks, consent and budget rechecked. Preserve existing functionality and approved
Round 3 decisions."

**Design basis**: autocreator.md section 6 ("Provider handoff reads durable structured musical state, not raw prior
conversation. Context minimization by scope, actual payload preview, consent and endpoint allowlist ... rate/cost/token
budget persisted across restart"; "User can pause/cancel and continue offline or switch provider for unfinished tasks";
"A declined network request never silently chooses another remote provider"). Builds on MG-360 task assignment, MG-361
role context, MG-494 resume router (person-only switch, consent confirmation, unresolved requests refused), MG-485
budget ledger, MG-486 consent gate (host side) and MG-341 request journal.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker. No real provider is contacted; provider profiles in tests are opaque test ids.

- Q: Which tasks may move? → A: Exactly those the MG-360 assignment rule allows to be reassigned (queued, ready, failed,
  interrupted, cancelled), minus tasks with an unresolved request or tool-loop turn, offline-only roles for provider
  targets, and tasks already on the target. Succeeded tasks never move.
- Q: Which budget is rechecked? → A: The MG-485 session budget named by the host for this session; at least one request
  per moving task must remain under its request limit, and a reached known-cost limit refuses. Unknown-cost attempts
  are named in the text.
- Q: When is consent checked? → A: When the person presses Hand off, through the host's consent gate for the target
  provider and model; the core refuses a provider target without that confirmation (MG-494 rule).
- Q: Is the handoff atomic across tasks? → A: Each task is one MG-360 reassignment (its own transaction). All checks run
  first; a failure mid-way leaves earlier tasks switched and names the failing task (each switch is a valid, recorded
  person's decision).
- Q: What does the context preview contain? → A: The MG-361 role context of the first moving task (bounded,
  minimized, from the workspace) as formatted text, plus size, estimated tokens, hash, base revision and tool names of
  every moving task.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Move unfinished work to another provider (Priority: P1)

The musician opens the handoff dialog, chooses a role (or every role) and a target - another provider profile such as a
local Qwen server, or offline work - and sees a table of that role's tasks: which will move and which stay, with the
reason (done tasks stay and are never sent again; tasks in progress stay; tasks with a request whose outcome is unknown
stay until the musician decides it; roles that work offline only stay; tasks already on that provider stay). Pressing
"Hand off" moves only the listed unfinished tasks; nothing is sent until a moved task next runs.

**Why this priority**: The scope and the acceptance criterion "no resending completed tasks".

**Independent Test**: With one done, one running and one queued task of a role, hand off to a provider: only the queued
task's provider changes; the done and running tasks keep theirs; the request journal is unchanged.

**Acceptance Scenarios**:

1. **Given** a done task of the role, **When** the musician hands off, **Then** it keeps its provider and its result,
   and no request is created for it.
2. **Given** a running or waiting-for-review task, **When** the musician hands off, **Then** it stays with its provider.
3. **Given** a task with an unknown request outcome, **When** the preview is shown, **Then** it stays with the reason
   that it may already have been charged.
4. **Given** the handoff is applied, **When** the project is reopened, **Then** the moved tasks still use the new
   provider.

---

### User Story 2 - See the context before deciding (Priority: P1)

Before handing off, the musician sees the exact structured context the new provider would work from for the first task
that moves: the task's scope, the notes in scope, the compressed song summary, locks, constraints and tool names - the
saved song state, never an earlier provider conversation - with its size.

**Why this priority**: "With context preview".

**Independent Test**: The preview text is the role-context document of the task (schema `mg.role.context/1`) built from
the workspace and contains no song title or conversation text.

**Acceptance Scenarios**:

1. **Given** a task that will move, **When** the preview is shown, **Then** it contains that task's structured context
   and its size and hash are listed for every moving task.
2. **Given** no task will move, **When** the preview is shown, **Then** it says nothing would be sent.

---

### User Story 3 - Consent and budget are checked again at the moment of handoff (Priority: P1)

For a provider target the dialog says consent is needed; pressing Hand off runs the consent check for that provider and
model, and declining changes nothing. The session budget is checked again when the musician presses Hand off: without a
budget, or with fewer remaining requests than tasks to move, or with the cost limit reached, nothing changes and the
dialog says why. Unknown costs are named, never counted as zero. Offline needs neither consent nor budget.

**Why this priority**: The acceptance criterion "consent and budget rechecked".

**Independent Test**: A budget with 2 requests left and 3 tasks to move refuses the handoff; narrowing to 2 tasks
allows it; declining consent changes nothing; offline needs no consent.

**Acceptance Scenarios**:

1. **Given** consent is declined, **When** Hand off is pressed, **Then** no task changes.
2. **Given** an insufficient budget, **When** Hand off is pressed, **Then** no task changes and the reason names the
   remaining requests.
3. **Given** attempts of unknown cost, **When** the budget line is shown, **Then** it names them.

### Edge Cases

- Agents cannot hand off work (person only).
- Invalid target profile id: refused before any preview.
- Read-only project: preview shown, Hand off disabled with the reason.
- Same target as now: nothing to move.
- A task switched before a failure in the middle of applying stays switched; the error names the task.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to choose a role (or every role) of a session and a target profile or offline.
- **FR-002**: The preview MUST classify every task in scope as switch, keep (done), keep (in progress), keep (unknown
  request), keep (offline-only role) or keep (same provider), with a reason.
- **FR-003**: Done tasks MUST never be reassigned or re-sent by a handoff.
- **FR-004**: The preview MUST show the exact structured context of the first moving task and size/hash for each
  moving task; the context MUST come from the saved song state, not from earlier provider exchanges.
- **FR-005**: For a provider target, the consent check MUST run when the person presses Hand off; without it nothing
  changes.
- **FR-006**: The budget MUST be checked at the moment of handoff: a named session budget must exist, its remaining
  requests must cover the moving tasks, and a reached cost limit refuses; unknown costs are named.
- **FR-007**: Applying MUST reassign only the moving tasks through the existing person-only provider switch and MUST
  NOT send anything or restart any task.
- **FR-008**: Only the person may hand off; read-only projects refuse.
- **FR-009**: Every control MUST be keyboard reachable with accessible names and descriptions.

### Key Entities

- **Handoff scope**: session, role (or all), task keys (or all).
- **Handoff target**: profile ("offline" or a profile id), display label, model label.
- **Task plan**: task, state, current provider, action, reason, context summary (size, estimated tokens, hash, base
  revision, tools).
- **Budget check**: required, label, limits, usage, remaining requests, sufficient, text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 done tasks change provider in any handoff.
- **SC-002**: 0 requests are recorded by preview or handoff (request journal unchanged).
- **SC-003**: Declined consent or an insufficient budget leaves every task's provider unchanged.
- **SC-004**: After reopening, the moved tasks still use the new provider.

## Assumptions

- The consent check itself is the host's MG-486 consent gate; the dialog calls it through a replaceable function and
  treats a missing gate as "no consent".
- One request per moving task is the minimum budget needed (a conservative floor; actual requests may be more).
- The dialog is standalone; shell placement belongs to MG-466.

## Non-goals

- Running tasks or sending requests.
- Deciding unknown requests (MG-494 resume overview).
- Changing provider profiles or credentials.
