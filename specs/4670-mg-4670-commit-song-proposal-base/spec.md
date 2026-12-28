# Feature Specification: MCP commit_song refuses a proposal prepared on an older version of the song

**Feature Branch**: `spec/high-4670-4688` (ledger id MG-4670, spec folder `specs/4670-mg-4670-commit-song-proposal-base`)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4670 (reserve; research R251 confirmed LOST WORK, HIGH; first read under MG-3757 FR-004). Allocation note:
`C:/GIT/MidiGenesis-tmp/alloc-after-q.md`, 22:43 entry.

## Background (facts at 3fc1a5524d)

- `workspace.revise_song` records each proposal with the revision it was prepared on (`src/mcp/workspace.cpp:596`,
  `p.baseToken = baseRevision`) and its whole proposed song (`:597`).
- `workspace.commit_song` (`src/mcp/workspace.cpp:606-630`) builds the commit from the caller's `base_revision`
  (`:619`) and the proposal's whole song (`:620`). It never compares the proposal's own base with the caller's
  `base_revision` or with the song's head.
- The service refuses a commit only when the caller's token differs from the branch head
  (`src/workspace/service.cpp:607-611`, `ws.service.stale`). A caller that passes the current head token therefore passes.
- Harm: two proposals A and B are prepared on revision r2. A is committed (head r3). B is then committed with
  `base_revision` = r3. B's whole song, made from r2, replaces r3, so every unlocked change A made is silently undone.
  r3 stays in history, but nobody is told. The existing test passes only r2 for B
  (`tests/core_standalone/mcp_session_song_check.cpp:180-192`), so it never reaches this case.
- The studio's accept path was traced and does not have the fault: a live session refuses when the song moved since the
  session was prepared (`src/gui/composer_session.cpp:827-833`) and passes the pending change's own base to the session
  state check (`:835-844`); a restored session commits its stored candidate against the proposal's own recorded base
  (`:920-921`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An assistant's second proposal never undoes its first (Priority: P1)

An assistant working over MCP prepares two changes from the same version of a song, commits the first, then tries to
commit the second while naming the new head. The commit is refused as stale, nothing is stored, the first change stays in
the song, and the answer tells the assistant to prepare the change again on the current version.

**Why this priority**: this is the lost-work fault: a person's song loses an accepted change with no notice.

**Independent Test**: through the MCP handler, revise twice from r2, commit A, commit B with the new head r3; the answer is
`ws.service.stale`, the head is still r3 and the song still holds A's change.

**Acceptance Scenarios**:

1. **Given** proposals A and B both prepared on r2 and A committed (head r3), **When** B is committed with
   `base_revision` r3, **Then** the call is refused with `ws.service.stale`, the head stays r3, no version is added and the
   song at r3 still holds A's change.
2. **Given** the same state, **When** B is committed with `base_revision` r2, **Then** it is refused with
   `ws.service.stale` as today (regression).
3. **Given** a proposal C prepared on the current head r3, **When** it is committed with `base_revision` r3, **Then** it is
   stored as today (one new version, recorded as the assistant's change).

---

### User Story 2 - The refusal says what to do (Priority: P2)

The refusal names the version the proposal was prepared on and the version the song is at now, and says to prepare the
change again. The refused proposal is kept, so the assistant can still read what it was.

**Why this priority**: an assistant needs a clear next step, and a refused change must not vanish without a trace.

**Independent Test**: the refusal text of scenario 1.1 contains both revision tokens; a second commit of the same
proposal is refused the same way (not `mcp.workspace.unknown_proposal`).

**Acceptance Scenarios**:

1. **Given** the refused commit of 1.1, **When** the answer is read, **Then** its message names r2 and r3 and asks for the
   change to be prepared again (owner wording).
2. **Given** the refused commit of 1.1, **When** the same proposal id is committed again with r3, **Then** it is refused
   with `ws.service.stale` again and nothing is stored.

### Edge Cases

- The caller passes a token that matches neither the proposal's base nor the head: refused `ws.service.stale` (the
  service check, unchanged).
- The caller passes the proposal's base but the head has moved: refused `ws.service.stale` (unchanged).
- A no-op proposal on the current head keeps its current refusal (unchanged).
- A session restricted to a role is refused `mcp.workspace.propose_only` before the base check (unchanged order).
- A refused commit writes no version and no event; the MCP answer is its only record.
- Only this tool changes. Stage-time checks in `workspace.revise_song` stay as they are.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `workspace.commit_song` MUST refuse a proposal whose recorded base revision differs from the song's
  current head, with code `ws.service.stale`, before anything is written, whatever `base_revision` the caller passes.
  Given proposals A and B on r2 and A committed (head r3), When B is committed with `base_revision` r3, Then it is
  refused `ws.service.stale` and the head and the song are unchanged.
  Planted-fault test: with the comparison removed, the new-head case of `core.mcp_session_song_mg3757` fails (B
  is stored and A's change is gone).
- **FR-002**: The refusal message MUST name the proposal's base revision and the current head and ask for the change to
  be prepared again (owner wording). Given the refusal of FR-001, When its message is read, Then it contains both
  tokens. Planted-fault test: a message without the proposal's base token fails the check.
- **FR-003**: A refused proposal MUST stay in the session unchanged, and committing it again MUST be refused the same
  way. Given the refusal of FR-001, When the same proposal is committed again with r3, Then the code is
  `ws.service.stale`, not `mcp.workspace.unknown_proposal`. Planted-fault test: erasing the proposal on refusal fails
  this case.
- **FR-004**: A proposal prepared on the current head MUST commit as today. Given C prepared on r3 (the head), When it is
  committed with r3, Then one version is added, recorded as the assistant's change, and the proposal is removed.
  Planted-fault test: comparing against the wrong token (for example the song's first revision) refuses C and fails.
- **FR-005**: The studio's accept paths MUST keep refusing a change prepared on an older version (traced in the
  Background; no code change). Given a live composer session whose song moved, When a staged change is approved,
  Then it is refused `ws.service.stale` and nothing is stored. Planted-fault test: the existing composer-session stale
  test is named in the plan as the regression and must stay green.

### Key Entities

- **Proposal**: an assistant's prepared change in an MCP session: id, the revision it was prepared on, the whole proposed
  song, its diff.
- **Song head**: the current revision of the session song's working branch.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested cases, a proposal prepared on any revision other than the head is refused and leaves the
  song byte-identical (same head token, same content hash).
- **SC-002**: The new-head case (two proposals from one base, the second committed with the new head) is covered by an
  automated test that fails when the fix is removed.
- **SC-003**: Proposals prepared on the head commit exactly as before: the existing MG-3757 test cases stay green.

## Clarifications

### Session 2026-12-24

Autonomous run: each question is answered with a documented default (lead decision, reversible).

- Q: Refuse on a base mismatch, or merge three ways like the studio merge action? → A: Refuse with `ws.service.stale`.
  It is the conservative choice, matches what the tool already does for an old caller token and what the studio does,
  and needs no new conflict reporting in the MCP answers. A three-way commit is left as a later option (open decision for
  the owner, not in this id).
- Q: Keep or drop the refused proposal? → A: Keep it unchanged; the session closes with it as today.
- Q: Which check runs first when the proposal's base and the caller's token are both wrong? → A: The proposal-base check
  runs first; both refusals carry `ws.service.stale`, so the code is the same either way and the message names the
  proposal's base (FR-002).
- Q: Is the base compared by the whole revision token or by the revision id only? → A: By the whole token string as the
  service compares it (`service.cpp:609`), so a token of the same revision with another content hash is also stale.
- Q: Does a refused commit leave any trace in the song's history or events? → A: No. Nothing is written, as for every
  other stale refusal; the MCP answer is the only record (MCP session songs are in memory, MG-3757 FR-006).

## Assumptions

- MCP session songs live in memory only (MG-3757 FR-006); no stored data needs migration.
- The refusal message is new text that an assistant may show a person, so its wording goes to the owner wording list.
- The tool catalogue and schemas do not change (same inputs, same answer shape; one more refusal case).
- Sending and privacy: the fix adds no provider call, send or resend, and never switches the commit to another path
  (no automatic three-way merge); the refusal message carries the proposal id and revision tokens only, no song content.
- Evidence: the CTest output of `core.mcp_session_song_mg3757` and the studio regression from the part's targeted run and
  the batch gate's run folder, and the planted-fault outcomes in the implementing commit messages.
- Overlaps: MG-3757 (MCP session songs: FR-004 caller base check and FR-006 in-memory songs, both kept); the studio's
  stale refusal is kept unchanged (FR-005).
