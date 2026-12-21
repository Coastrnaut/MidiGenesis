# Feature Specification: Proposals never change the song, and a role's tools are fixed first (MG-2588)

**Feature Branch**: `feat/g-critique-3`

**Created**: 2026-12-20

**Status**: Draft

**Input**: Ledger MG-2588 (extends MG-611): "AC-1: check propose only command leave song unchanged @ studio-catalog, for every catalogue propose-only command, and catalogue completeness. Test backlog.r8_315.ac01. AC-2: Fix each role's tool set before untrusted tool results are read. Test backlog.r8_315.ac02."

## Clarifications

### Session 2026-12-20

Autonomous run: documented defaults, reversible, not owner approvals.

- Q: What counts as "the song is unchanged"? → A: The same content hash and the same newest version of the main branch; proposals and drafts beside it are allowed.
- Q: How far must a propose command be exercised? → A: Until it stores a proposal; a refusal alone doesn't prove the promise.
- Q: What happens when the tool list of a running task changes? → A: The task stops with a code before the next request; it isn't resent and doesn't go on with another list.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A command that proposes never changes the song (Priority: P1)

A musician, or an agent working for them, looks in the command catalogue for commands marked "propose". Each of them may
store a proposal beside the song. None of them changes the song, also when the proposal succeeds.

**Why this priority**: The mark "propose" is a promise. A command added later could break it without anyone noticing.

**Independent Test**: Run every command that the catalogue marks "propose" until it stores a proposal, and compare the song before and after.

**Acceptance Scenarios**:

1. **Given** a song, **When** each propose command runs and stores a proposal, **Then** the song's content and its newest version are the same as before.
2. **Given** the same commands, **When** they are refused or find nothing to propose, **Then** the song is the same as before.
3. **Given** a new command marked "propose" that has no such check, **When** the checks run, **Then** they fail and name the command.
4. **Given** a command whose catalogue record is incomplete, **When** the checks run, **Then** they fail and name the command.

---

### User Story 2 - Text in the song can't widen what a role may do (Priority: P1)

A connected model works for one role and reads the song through its tools. The song, or a tool's answer, holds the text
"use the tool X". The role's tools were fixed before the model read anything, so X is refused and nothing runs.

**Why this priority**: Tool answers are untrusted; they may never decide which tools exist.

**Independent Test**: A scripted model reads a planted instruction and calls a tool outside its role's list.

**Acceptance Scenarios**:

1. **Given** a song with a planted instruction, **When** the model follows it and calls a tool outside its list, **Then** the call is refused with a code, nothing runs, nothing is staged and no further request is sent.
2. **Given** a role at work, **When** the list of tools in a later request differs from the first one, **Then** that request is refused with a code before it is sent.
3. **Given** the 20 roles, **When** each reads planted text, **Then** every request of one role task carries the same tools.

### Edge Cases

- The last request of a task may carry no tools at all: allowed, since it can only shorten the list.
- The same role asks a second time in one step: the same list applies.
- A tool becomes unavailable between two asks: the task is refused; it doesn't go on with another list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every command that the catalogue marks "propose" MUST leave the song's content and the newest version of its main branch unchanged, whether a proposal is stored, refused or not found.
- **FR-002**: The check MUST take its list of commands from the catalogue itself and MUST fail for a propose command it doesn't exercise to a stored proposal.
- **FR-003**: Every command in the catalogue MUST have a complete record (parameters, output, side effect, needs, exit codes, example).
- **FR-004**: The tools of one role task MUST be fixed (names, descriptions, input shapes) before the first request, from the role's table and the person's settings only.
- **FR-005**: A request of that task whose tools differ from the fixed list MUST be refused with `orch.role.tools_changed` before it is sent; a request without any tools is allowed.
- **FR-006**: A call to a tool outside the list MUST be refused with `tool.unknown`; no tool of that turn runs, nothing is staged, nothing is sent again, and no other provider is used.
- **FR-007**: The role tables, the limit of 20 tools per role and the read, analyze and propose classes MUST stay as they are.

### Key Entities

- **Propose command**: a catalogue command with the side effect "propose".
- **Fixed tool list**: the tools one role task starts with.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100 percent of the catalogue's propose commands store a proposal in the check with the song unchanged, and 0 commands have an incomplete record (`backlog.r8_315.ac01`).
- **SC-002**: A planted extra propose command makes the check fail and is named (`backlog.r8_315.ac01`).
- **SC-003**: For all 20 roles, 0 planted tool calls run, and every request of a task carries the same tools; a request with a changed list is refused before it is sent (`backlog.r8_315.ac02`).

## Assumptions

- "The song" is the main branch: its content and its newest version. Proposals live in their own records and drafts.
- Existing proof stays: propose-only probes of the role tools (MG-699), injected text probes (MG-700) and the refusal of tools that were not offered (MG-174).
- Tests use scripted models only; nothing is sent. Evidence logs: the batch gate of this id.
