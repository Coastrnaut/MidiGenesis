# Feature Specification: Lock override records the real actor

**Feature Branch**: `feat/mg-1226-1239-workspace`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1226. Owner decision PG-02 'Record the real actor': a script or model driving the
command line (studio, midigenesis_ws) cannot clear a lock as the person; --allow-lock-override keeps working and the
version record shows whether a person at a terminal, a scripted non-interactive session or an agent session cleared
the lock, never user:lock-override for every caller. A lock clear plus an edit of the locked unit in one commit is
refused unless the actual acting caller may unlock."

## Clarifications

### Session 2026-12-12

Resolved by the agent with reversible defaults (no owner question, per the standing autonomy rule):

- Q: Should an agent session or a script that passes `--allow-lock-override` be refused instead of recorded? → A: Recorded, not refused (owner decision PG-02 "Record the real actor"; the flag keeps working for every caller).
- Q: Which author type do the script and agent-session override labels read back as? → A: Person (the override flag is the person's standing permission); the exact label tells the three apart, and the provenance badge shows system (script) or unknown provider (agent session).
- Q: Which caller wins when an agent marker is set and standard input is a terminal? → A: Agent session (an agent's shell may emulate a terminal).
- Q: What does a library caller that does not state its driver default to? → A: Script, so no caller is recorded as the person by default.
- Q: Which combined commits count as "a lock clear plus an edit of the locked unit"? → A: Any commit whose lock summary loses a lock while the formerly locked notes, chords or sections change; restore, undo and redo kinds may do this for a permitted caller, `lock_change` never (RP-179 C07 #6 stays).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Honest record of who cleared a lock (Priority: P1)

A person reviews the history of a song and sees which versions cleared a lock. Today every command-line clear with
`--allow-lock-override` is recorded as `user:lock-override`, even when a script or an AI agent ran the command. The
person needs to see who really acted: themselves at a terminal, an unattended script, or an agent session.

**Why this priority**: the owner's decision PG-02 is exactly this record; locks protect the person's music and the
history must not attribute an agent's or script's unlock to the person.

**Independent Test**: clear a lock three times through the command line with `--allow-lock-override`, once as a
person at a terminal, once from a script (no terminal) and once from an agent session, and read the history.

**Acceptance Scenarios**:

1. **Given** a song with a locked track, **When** a person at an interactive terminal clears the lock with
   `--allow-lock-override`, **Then** the new version's author is `user:lock-override` and its author type is person.
2. **Given** the same song, **When** a script without a terminal clears the lock with the flag, **Then** the author
   is `script:lock-override`.
3. **Given** the same song, **When** a command run inside an agent session (an AI coding agent's shell, or a session
   that declares itself an agent session) clears the lock with the flag, **Then** the author is
   `agent-session:lock-override`, even if the agent's shell has a terminal.
4. **Given** the studio window (an interactive person, no command line), **When** the person unlocks, **Then** the
   author stays `user`.

---

### User Story 2 - A clear and an edit of the locked unit in one commit (Priority: P1)

A single commit that both clears a lock and changes the material that was locked is accepted only when the acting
caller is permitted to unlock; otherwise it is refused and nothing is written.

**Why this priority**: the planted failure is an implementation that accepts that combined commit atomically for
any caller.

**Independent Test**: build a song with a locked track, prepare one commit whose content clears the lock and changes
a note of that track, and submit it as each kind of caller.

**Acceptance Scenarios**:

1. **Given** a locked track, **When** an agent, or a command line without `--allow-lock-override`, submits a
   restore-kind commit that clears the lock and changes the track's notes, **Then** it is refused
   (`ws.service.not_permitted` or `ws.service.lock_override_required`) and the branch head, history and stored
   versions are unchanged.
2. **Given** the same commit, **When** a person (the studio, or the command line with the flag) submits it, **Then**
   it is accepted and recorded with that real actor.
3. **Given** a `lock_change` kind commit that clears a lock and edits the unlocked notes, **When** any caller submits
   it, **Then** it stays refused with `ws.service.lock_change_content` (an unlock and an edit are two versions).

---

### User Story 3 - The flag keeps working (Priority: P2)

Existing scripts and fixtures that pass `--allow-lock-override` keep clearing locks; only the recorded author label
becomes honest.

**Independent Test**: the existing workspace service and studio edit lock fixtures pass unchanged except for the
author label they expect.

**Acceptance Scenarios**:

1. **Given** the existing lock fixtures, **When** they run, **Then** every clear with the flag succeeds and every
   clear without it is refused with `ws.service.lock_override_required`.

### Edge Cases

- An agent session that also has an interactive terminal is recorded as an agent session (the agent marker wins).
- An agent marker set to an empty value or `0` is not an agent session.
- A command that clears no lock records the plain actor label as before (no override label).
- Versions written before this feature keep their stored author `user:lock-override` and still read as a person.
- A change that clears only a track identity key (no summary key) still counts as a clear.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every command-line host (studio command family and midigenesis_ws) MUST classify its caller as one of
  person-at-terminal, script, or agent-session before any workspace change, and pass that classification with the
  caller identity; the classification is never read from a request payload.
- **FR-002**: The classification MUST be: agent-session when an agent-session marker is present in the environment
  (`MIDIGENESIS_AGENT_SESSION`, `CLAUDECODE` or `CODEX_SANDBOX` set to a non-empty value other than `0`); otherwise
  person-at-terminal when standard input is an interactive terminal; otherwise script.
- **FR-003**: A version in which a command-line caller cleared a lock with the override MUST record the author
  `user:lock-override` (person-at-terminal), `script:lock-override` (script) or `agent-session:lock-override`
  (agent session).
- **FR-004**: The library default for a command-line caller whose driver is not stated MUST be script (never the
  person).
- **FR-005**: All three override authors MUST read back as valid authors with author type person (the override flag
  is the person's standing permission) and the history MUST show the exact author label.
- **FR-006**: The provenance badge MUST show person for `user:lock-override`, system for `script:lock-override` and
  unknown provider for `agent-session:lock-override`.
- **FR-007**: A single commit that clears a lock and changes the formerly locked material MUST be accepted only from
  a caller permitted to unlock (a person in the studio, or a command line with the override); from any other caller
  it MUST be refused with nothing stored. A `lock_change` that also changes content stays refused for every caller.
- **FR-008**: `--allow-lock-override` MUST keep its meaning on every command that accepts it; without it a
  command-line clear stays refused with `ws.service.lock_override_required`.
- **FR-009**: Only the resulting author label is stored; the values of environment markers, terminal names and any
  other detection input are never stored, logged or sent anywhere.

### Key Entities

- **Caller driver**: who is really behind a command-line caller: person-at-terminal, script or agent-session.
- **Override author**: the author label stored with a version that cleared a lock through the override.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture, 3 of 3 override clears (person, script, agent session) record 3 distinct, correct
  author labels; a recorder that writes `user:lock-override` for every caller fails the check.
- **SC-002**: 100% of combined clear-and-edit commits from callers not permitted to unlock are refused with the
  branch head and version count unchanged; the permitted person's combined commit is accepted.
- **SC-003**: The existing lock fixtures pass: every flagged clear succeeds and every unflagged clear is refused.

## Assumptions

- Detection is best effort: a program can fake a terminal or hide a marker. The owner chose "record the real actor"
  over refusing scripts, so the record is honest for ordinary use and the flag keeps working.
- `CLAUDECODE` (Claude Code), `CODEX_SANDBOX` (Codex) and the product's own `MIDIGENESIS_AGENT_SESSION` are the agent
  markers; more can be added later without a schema change.
- Stored authors stay within the 32-byte author limit; no schema migration is needed.
- The MCP host already acts as an agent (`agent:<role>`) and cannot clear locks; it is unchanged.
