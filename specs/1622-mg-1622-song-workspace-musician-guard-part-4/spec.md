# Feature Specification: An agent with shell access cannot change a lock

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1622 (CAP-0225 AC-4): an agent, even one with shell access, cannot change a lock without the person's confirmation. Test
`backlog.cap_0225.ac04_agent_cannot_change_lock` [fail: a lock change from an agent identity commits].

**Already on main**: an agent acting through the musical tools (MCP, in-app roles) is refused any lock change (`ws.service.not_permitted`,
src/workspace/service.cpp:610-612). The gap is the command line: an agent that runs the command-line tools in its own shell is classified as
an agent session (MG-1226, include/midigenesis/workspace/cli_driver.h) but still acts as the person; with `--allow-lock-override` its lock
clear commits (recorded with the agent-session author), and it may set new locks with no flag at all. Test of today's behaviour:
`core.workspace_lock_override_actor` (tests/core_standalone/workspace_lock_override_actor_check.cpp).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Which error code does the refusal use? â†’ A: `ws.service.not_permitted`, the code agents already get through the musical tools, so every
  caller sees one rule
- Q: Does "the person's confirmation" mean a prompt inside the agent's session? â†’ A: No: the agent's own shell cannot prove a person; the
  person confirms by making the change themselves (studio or their own terminal). A stronger in-session confirmation needs an owner ruling
- Q: Do branch create, chart close or other command-line actions change locks? â†’ A: Only commits that change the lock summary are checked;
  every command-line path reaches the same service check, so one rule covers all of them

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Locks stay the person's, whoever holds the shell (Priority: P1)

A musician locks the chorus melody and lets a coding agent work on the song from its own shell. The agent tries to unlock the chorus with
the command line's override flag, and to lock the bass. Both are refused with a message that the person must make lock changes themselves
(in the studio, or by running the command in their own terminal). The musician's own lock changes keep working.

**Why this priority**: a lock is the person's promise to themselves; an agent that can lift it silently makes every lock meaningless.

**Independent Test**: a workspace song with a locked track; an agent-session command-line caller tries to clear it (with and without the
override flag) and to set a new lock; each is refused and nothing is stored; the person's command-line caller with the flag still clears it.

**Acceptance Scenarios**:

1. **Given** a locked track, **When** an agent-session command-line caller clears it with the override flag, **Then** it is refused, the
   message says lock changes need the person, and nothing is stored.
2. **Given** an unlocked track, **When** an agent-session caller locks it, **Then** it is refused the same way.
3. **Given** the same song, **When** an agent through the musical tools changes a lock, **Then** it is refused as today.
4. **Given** the same song, **When** the person at a terminal clears the lock with the override flag, **Then** it is stored and recorded as
   today.
5. **Given** an agent-session caller, **When** it edits unlocked material, **Then** the edit is stored as today.

### Edge Cases

- Undo, redo or restore of an earlier lock change by an agent session counts as a lock change and is refused.
- A script (no terminal, no agent marker) keeps today's rules: a lock clear needs the override flag and is recorded as a script.
- An agent can hide its session markers; the rule then falls back to the script rules (override flag needed, recorded as a script). This is a
  stated limit, not a guarantee (see Assumptions).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A lock change (setting or clearing a track, chord, note, section or region lock) from an agent-session command-line caller
  MUST be refused, with or without the override flag, and MUST store nothing.
- **FR-002**: The refusal message MUST say that lock changes need the person and where the person can make them.
- **FR-003**: Lock changes by the person (studio, or their own terminal) and by scripts MUST keep today's rules and records.
- **FR-004**: Edits of unlocked material by any caller MUST be unchanged.
- **FR-005**: Stored versions, including earlier agent-session override records, replay unchanged.

### Key Entities

- **Agent session**: a command-line caller whose environment carries an agent marker (MG-1226).
- **Lock change**: any change of the lock summary of a version.

## Success Criteria *(mandatory)*

- **SC-001**: 0 of 3 agent-session lock attempts (clear with flag, clear without, set) store anything.
- **SC-002**: The person's and the script's lock changes give the same result and record as before (3 of 3 cases).
- **SC-003**: Planted faults (agent session treated as the person; override flag accepted from an agent session; set-lock not checked) make
  the test fail.

## Assumptions

- **Song kinds**: workspace songs (every command-line path that reaches the workspace service). Classic .mgproj files edited by hand or by a
  command-line tool outside the workspace skipped region locks until MG-3928 (slot 8); this feature covers them only once MG-3928 routes
  those edits through the same lock check, and says so in its test.
- Detection of an agent session is by MG-1226's environment markers; an agent that removes them is treated as a script. Stronger proof of a
  person (for example a typed confirmation at a real terminal) needs an owner ruling.
- This narrows MG-1226 (owner PG-02 "Record the real actor"): agent-session lock clears were recorded, now they are refused. Chosen as the
  conservative reading of a security rule; reversible; reported as a ruling to confirm.
- Offline; no provider calls or spend; no metric registry rows; no GUI change.
