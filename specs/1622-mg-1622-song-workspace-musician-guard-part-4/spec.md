# Feature Specification: An agent with shell access cannot change a lock

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1622 (CAP-0225 AC-4): an agent, even one with shell access, cannot change a lock without the person's confirmation. Test
`backlog.cap_0225.ac04_agent_cannot_change_lock` [fail: a lock change from an agent identity commits].

**Already on main**: an agent acting through the musical tools (MCP, in-app roles) is refused any lock change (`ws.service.not_permitted`). A
command line clears a lock only with `--allow-lock-override`, and the version then names the real driver: `user:`, `script:` or
`agent-session:lock-override` (MG-1226, owner PG-02). This feature adds the test that an agent session can't clear a lock quietly; it changes no code.

**Moved to MG-4632** (PM ruling 2026-12-24, waits for a yes): refusing an agent session's lock changes even with the flag. Until then an agent session that
passes the flag does clear a lock, and it can set a new lock without the flag, as any command line can.

## Clarifications

### Session 2026-12-30

- Q: Which part is built here? → A: The former FR-001 and FR-002 (refusal with the flag, and its message) are dropped; they belong to MG-4632. What
  stays is today's rule under test. The answers of 2026-12-22 about the refusal's code and message apply to MG-4632 only.

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Which error code does the refusal use? → A: `ws.service.not_permitted`, the code agents already get through the musical tools, so every
  caller sees one rule
- Q: Does "the person's confirmation" mean a prompt inside the agent's session? → A: No: the agent's own shell cannot prove a person; the
  person confirms by making the change themselves (studio or their own terminal). A stronger in-session confirmation needs an owner ruling
- Q: Do branch create, chart close or other command-line actions change locks? → A: Only commits that change the lock summary are checked;
  every command-line path reaches the same service check, so one rule covers all of them

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An assistant in a shell can't quietly unlock my music (Priority: P1)

A musician locks a note and lets a coding agent work on the song from its own shell. The agent tries to unlock it, and to go back to the version before
the lock. Both are refused, name the override flag, and store nothing. If the flag is given, the version says that an agent session used it.

**Why this priority**: a lock is the person's promise to themselves; it must not disappear without a trace.

**Independent Test**: a workspace song with a locked note; an agent-session command-line caller clears it and restores the version before it, both
without the flag; each is refused and nothing is stored.

**Acceptance Scenarios**:

1. **Given** a locked note, **When** an agent session clears it without the flag, **Then** it is refused with
   `ws.service.lock_override_required` and nothing is stored.
2. **Given** the same song, **When** an agent session restores the version before the lock without the flag, **Then** it is refused the same way.
3. **Given** the same song, **When** an agent through the musical tools changes a lock, **Then** it is refused as today.
4. **Given** the same song, **When** a person, a script or an agent session clears the lock with the flag, **Then** it is stored and the version names
   which of the three it was.
5. **Given** an agent session, **When** it edits unlocked material, **Then** the edit is stored as today.

### Edge Cases

- A script (no terminal, no agent marker) keeps today's rules.
- An agent can hide its session markers; it is then treated and recorded as a script. This is a stated limit, not a guarantee.
- A song text that declares a lock, compiled by an agent session, is not a lock change: the service refuses it as today (`ws.service.locked`).
- Tests run in an agent's own terminal see no agent marker unless they set one, so they give the same result everywhere.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**, **FR-002**: moved to MG-4632.
- **FR-003**: Lock changes by the person (studio, or their own terminal) and by scripts MUST keep today's rules and records.
- **FR-004**: Edits of unlocked material by any caller MUST be unchanged.
- **FR-005**: Stored versions, including earlier agent-session override records, replay unchanged.

### Key Entities

- **Agent session**: a command-line caller whose environment carries an agent marker (MG-1226).
- **Lock change**: any change of the lock summary of a version.

## Success Criteria *(mandatory)*

- **SC-001**: 0 of 2 agent-session attempts without the flag (clear, restore) store anything.
- **SC-002**: The person's, the script's and the agent session's flagged clears are each recorded under their own name (3 of 3).
- **SC-003**: A planted service that ignores the missing flag, or that records an agent session as a script, makes the test fail.

## Assumptions

- **Song kinds**: workspace songs (every command-line path that reaches the workspace service). Classic .mgproj files edited by hand or by a
  command-line tool outside the workspace skipped region locks until MG-3928 (slot 8); this feature covers them only once MG-3928 routes
  those edits through the same lock check, and says so in its test.
- Detection of an agent session is by MG-1226's environment markers; an agent that removes them is treated as a script.
- Offline; no provider calls or spend; no metric registry rows; no GUI change.
