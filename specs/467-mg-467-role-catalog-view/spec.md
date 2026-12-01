# Feature Specification: MG-467 Role catalog view

**Feature Branch**: `467-mg-467-role-catalog-view`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-467 Role catalog view: Display 20 existing role contracts and runnable capabilities. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Clearly distinguish available, assigned, skipped and completed roles. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-466 (first feature of the agent contribution visualization phase).
The 20 role contracts are the existing built-in role profiles (MG-218). What a role can actually do is what the
product already implements: the task kinds of the durable task plan (MG-358), the staged coordinator roles (MG-212),
whether the role may consult a model provider and the curated tool set it may be offered (MG-361). Whether a role is
assigned, skipped or completed in a song comes only from stored work: the durable orchestration session and its
tasks (MG-359/MG-360) or, for the studio's composer session, its stored session record (MG-330). This feature only
reads; it never assigns, starts, sends or changes anything.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): recommended options taken as documented reversible defaults, not owner
approvals. No owner blocker found.

- Q: Which roles count as runnable (able to be dispatched)? → A: A role is runnable when a durable-plan task kind maps to it or the staged coordinator runs it; the other built-in roles are "contract only". A provider being configured is not required.
- Q: How are a role's tasks in the composer session record (MG-330) mapped onto the four statuses? → A: Stored status words queued, running, waiting_review, failed, interrupted → assigned; approved, done → succeeded; skipped → skipped. Unknown words are reported as "unknown status" and count as assigned (needs attention), never as completed.
- Q: When does the catalog re-read stored work? → A: When it opens, when the source changes, when the song changes and on an explicit Refresh; it never polls on a timer and never caches statuses across songs.
- Q: What happens when the selected session cannot be loaded? → A: The catalog keeps showing all 20 roles with capabilities, sets every status to "unknown" and names the error code in plain words; no status is guessed.
- Q: Does a cancelled task with a succeeded sibling still make the role skipped? → A: No. Completed wins when at least one task succeeded and none is open; skipped only when every task ended without a result.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See every role and what it can really do (Priority: P1)

The musician opens the role catalog and sees all 20 roles, each with its title, stage, responsibilities, outputs,
inputs and limits, and its capabilities stated plainly: whether it proposes music changes, whether it may consult a
model provider or stays offline, which kinds of planned tasks or coordinator stages run it, and how many curated
tools a provider may be offered for it. A role that no current workflow dispatches is labelled "contract only - not
run automatically" instead of looking available.

**Why this priority**: Setting expectations about what the system can do (human-AI guideline 1) before any work starts.

**Independent Test**: With no song session, the catalog lists exactly the 20 built-in role ids in contract order;
each role's capability fields equal the values in the role, task plan, coordinator and tool tables; the roles with
neither a task kind nor a coordinator stage are labelled contract only.

**Acceptance Scenarios**:

1. **Given** no session, **When** the catalog opens, **Then** 20 roles are shown, runnable roles say "available" and the others "contract only".
2. **Given** an offline-only role, **Then** its capability line says it never consults a provider and has no tools.

---

### User Story 2 - Tell available, assigned, skipped and completed apart (Priority: P1)

With a song session selected, each role shows one status derived from that session's stored tasks: **available**
(runnable, no task of this role), **assigned** (at least one task of the role not finished: queued, ready, running,
waiting for approval, failed, interrupted or uncertain), **skipped** (tasks exist and every one ended without a
result: cancelled or skipped) or **completed** (every task finished and at least one succeeded). The status is shown
by word, by a distinct symbol and by colour, so it never depends on colour alone, and the exact task counts behind it
are listed (for example "assigned - 1 running, 2 succeeded of 3").

**Why this priority**: The feature's acceptance: clearly distinguish available, assigned, skipped and completed roles.

**Independent Test**: A stored session whose tasks give one role each of the four statuses shows exactly those four
words, four different symbols and the exact counts; reading changes nothing in the workspace.

**Acceptance Scenarios**:

1. **Given** a session with a harmony task running, **Then** the harmony specialist is "assigned" with "1 running".
2. **Given** a session whose form task succeeded, **Then** the form specialist is "completed".
3. **Given** a session whose only bass task was cancelled, **Then** the bass specialist is "skipped".
4. **Given** a session without a percussion task, **Then** the percussion specialist is "contract only" and the melody specialist (runnable, no task) "available".

---

### User Story 3 - Choose which session the catalog reflects (Priority: P2)

The musician can pick which stored session the statuses come from: any durable orchestration session of the song,
the studio's stored composer session, or none (capabilities only). The newest durable session is chosen by default (else the stored composer session, else none).

**Why this priority**: Songs can hold several sessions; statuses must name their source.

**Independent Test**: Switching the source between two stored sessions changes statuses to match each session's
tasks, and the panel names the source session.

**Acceptance Scenarios**:

1. **Given** two sessions, **When** the older one is selected, **Then** statuses follow its tasks and its id is named.
2. **Given** a stored composer session with a task "skipped", **When** it is selected, **Then** that role is "skipped".

### Edge Cases

- No workspace (legacy song file): capabilities are shown; statuses say that work is recorded only in a song workspace.
- A stored session that cannot be read (corrupt record): the catalog says so, shows capabilities and sets every status to "unknown" (never guessed).
- A composer-session task with a status word outside the known vocabulary: "unknown status", counted as assigned.
- A task whose role is not one of the 20 built-in roles: listed separately as "unknown role" with its count, never hidden or merged.
- A failed or interrupted task keeps its role "assigned" (needs attention), named with its state.
- A role with succeeded and cancelled tasks only: "completed" with both counts listed.
- Read-only workspace (second instance): reading works the same; nothing is written either way.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalog MUST list exactly the 20 built-in role contracts in contract order with title, stage, responsibilities, outputs, inputs and limits as stored in the role contract table.
- **FR-002**: For each role the catalog MUST show its capabilities from the existing implementation tables: proposes changes (yes/no), may consult a provider or offline only, the task kinds that run it, the coordinator stage that runs it, and its curated tool count.
- **FR-003**: A role with neither a task kind nor a coordinator stage MUST be labelled "contract only" (not run automatically) when it has no stored task.
- **FR-004**: With a session source, each role MUST show exactly one of available, assigned, skipped, completed (or contract only) derived from that source's stored tasks by the rules of User Story 2.
- **FR-005**: Every status MUST be conveyed by word and symbol in addition to colour, with exact counts per task state; no percentages or estimates.
- **FR-006**: Tasks with an unknown role MUST be reported separately with their counts.
- **FR-007**: The source MUST be selectable among stored durable sessions, the stored composer session and none; the default is the newest durable session, else the stored composer session, else none; the chosen source MUST be named.
- **FR-008**: Reading the catalog MUST NOT write to the workspace, start or queue work, or contact any provider or network.
- **FR-009**: The catalog MUST be keyboard navigable (role list and detail), with accessible names and a plain-text listing of every role and status.
- **FR-011**: The catalog MUST re-read stored work on open, source change, song change and explicit Refresh only (no timer polling).
- **FR-012**: When the source cannot be loaded every status MUST be "unknown" and the error named; capabilities stay visible.
- **FR-010**: Colours MUST come from the studio theme tokens so light, dark and high-contrast themes apply.

### Key Entities

- **Role catalog entry**: role contract fields, capabilities (proposes changes, provider use, task kinds, coordinator stage, tool count, runnable), status, task counts per state, plain-text summary.
- **Role catalog**: the 20 entries, the named source (session id, composer session, or none), unknown-role tasks, and any source problem.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 20 roles appear, in contract order, with capability values equal to the implementation tables.
- **SC-002**: For a fixture covering all four statuses, 100% of roles show the expected status word, a symbol unique to that status and the exact task counts.
- **SC-003**: Workspace branch heads, versions, sessions, tasks and events are identical before and after reading the catalog (zero writes), and no network attempt is made.
- **SC-004**: Every role and its status can be reached and read with the keyboard alone, and no status is conveyed by colour only.

## Assumptions

- "Runnable" means dispatched by an existing workflow: a task kind of the durable plan or a coordinator stage; it does not mean a provider is configured.
- Failed, interrupted and uncertain tasks count as assigned because they still need a person's decision.
- The catalog is a panel of the studio; docking it into the Studio 2.0 shell is left to the shell integration owner (seam reported), as with the MG-444 overlay panel.

## Non-goals

- Assigning, reassigning or starting roles (MG-360, MG-457..461).
- Per-task cards, progress map and timeline events (MG-468..470).
- Showing private model reasoning; only stored statuses and contract text are shown.
