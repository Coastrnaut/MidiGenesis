# Feature Specification: A song refined over MCP can be proposed by its candidate id

**Feature Branch**: `feat/mg-3948-3953-prompt-words`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-3953 (from RP-448): `evolve.refine_keep` keeps its best song only as a candidate in session memory. `song.propose` takes only score text. An assistant must send the whole score back as text or lose the refined song when the session ends. Let `song.propose` take `candidate_id` instead of `score`. The candidate keeps the revision it started from; stale, lock and approval rules are those of a normal proposal.

## What the code does today

- The song server (`midigenesis_ws_mcp`) is bound to one song workspace. It lists the session tools (`workspace.open_session`, `evolve.refine_keep` and others), but each of them ends with `mcp.workspace.unavailable`, because that server holds no sessions.
- The file server (`midigenesis_mcp`) holds sessions but has no song workspace, so it has no `song.propose`.
- No server lets a session start from the song of the workspace. The chain "refine, keep, propose" cannot be walked on either server. A candidate id alone would therefore not help: the session must also be able to open the song.

## Clarifications

### Session 2026-12-22

- Q: How does a session come to the song of the workspace? → A: the song is an entry in the existing list of projects and is opened with the existing tool; no new tool (default, nobody could be asked).
- Q: Is the base revision still required with a candidate id? → A: yes. The assistant names the revision it means, as with text; it must also be the one at which the song was opened.
- Q: Which refusal comes first when several apply? → A: read-only server, wrong combination of inputs, unknown session or candidate, other music, stale, then the lock check at storing.
- Q: How long is a discarded id known? → A: as long as its session is open, for the last 256 discarded ids; older ones count as unknown.
- Q: Do the AI roles inside the studio get the candidate id? → A: no. They have no session.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Propose a refined song by its id (Priority: P1)

A musician lets an assistant refine the song of the workspace. The assistant opens the song in a session, refines it, keeps the best version and proposes it by its id. The musician approves it in the studio.

**Why this priority**: today the refined song is lost or has to be sent back as a long text.

**Independent Test**: on the song server: open, refine, keep, propose by id, approve; compare the committed notes with the notes of the candidate.

**Acceptance Scenarios**:

1. **Given** the song server with leave to propose, **When** the assistant opens a session and lists its projects, **Then** the song of the workspace is in the list and can be opened with its current notes and locks.
2. **Given** a refined and kept candidate of that song, **When** it is proposed with its session, its id and the revision it started from, and the person approves it, **Then** the notes of the new version of the song equal the notes of the candidate (AC-1). Planted: the unchanged song is proposed instead; the check fails.
3. **Given** the same candidate, **When** its score is proposed as text in one song and by id in an equal song, **Then** both proposals have the same content hash.

---

### User Story 2 - The rules of a normal proposal hold (Priority: P1)

The musician can rely on it that a proposal by id can do nothing that a proposal by text cannot do.

**Why this priority**: a candidate can be old or can carry a change of locked notes.

**Independent Test**: change the song after opening it; propose; look at the branches of the song.

**Acceptance Scenarios**:

1. **Given** a candidate that started from revision A and a song that has moved on to revision B, **When** the candidate is proposed with A or with B, **Then** it is refused as stale (`ws.service.stale`) and nothing is stored (AC-2). Planted: the start revision is taken from the song at the moment of the proposal.
2. **Given** a candidate that changes a locked note, **When** it is proposed, **Then** it is refused with `ws.service.locked`, the message names the locked material, and nothing is stored (AC-2). Planted: the check of the locks is left out.
3. **Given** a server without leave to propose, **When** a candidate is proposed by id, **Then** it is refused as a proposal by text is, and nothing is stored.
4. **Given** a proposal by id that was accepted, **When** the song is read, **Then** its main branch is unchanged until the person approves.

---

### User Story 3 - A wrong id is named (Priority: P2)

The assistant gets a clear answer when the id cannot be used.

**Why this priority**: each cause needs another next step.

**Independent Test**: one call per cause; compare the codes.

**Acceptance Scenarios**:

1. **Given** an id that was never given out, **When** it is proposed, **Then** the answer is `mcp.workspace.unknown_candidate`.
2. **Given** a candidate that was discarded or undone, **When** it is proposed, **Then** the answer is `mcp.song.candidate_discarded`.
3. **Given** a candidate of another open session, **When** it is proposed, **Then** the answer is `mcp.song.candidate_other_session`.
4. **Given** a call with both score and candidate id, **When** it is sent, **Then** the answer is `mcp.song.propose_input` and nothing is stored (AC-3). Planted: the score is used silently.
5. **Given** a candidate that was made from other music than the song of the workspace, **When** it is proposed, **Then** the answer is `mcp.song.candidate_not_from_song`.

---

### User Story 4 - Proposals by text stay as they are (Priority: P1)

Assistants that send score text see no difference.

**Why this priority**: existing clients and the studio's own roles use it.

**Independent Test**: the existing contract tests of the song tools.

**Acceptance Scenarios**:

1. **Given** the calls of the existing tests with score text, **When** they are sent, **Then** each answer is as before (AC-4).
2. **Given** a call with neither score nor candidate id, **When** it is sent, **Then** it is refused and nothing is stored. Planted: such a call is accepted.
3. **Given** the AI roles inside the studio, **When** their tools are listed, **Then** `song.propose` has the same wording and the same fields as before.

### Edge Cases

- A session id without a candidate id, or a candidate id without a session id: `mcp.song.propose_input`.
- The candidate was made from another candidate of the same song: it counts as started from the revision at which the song was opened.
- The song moved on after it was opened: listing the projects again gives a new entry for the new revision; the old one stays usable for reading.
- The candidate equals the song: the answer is that of a proposal by text with an unchanged score.
- The session is closed after the proposal: the proposal stays in the song workspace.
- The song has no plan (it was imported or edited by hand): it can be opened and refined.
- A server without a song workspace: `song.propose` does not exist there; nothing changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The song server MUST offer sessions in memory, without any folder and without writing a file.
- **FR-002**: In a session of the song server, the list of projects MUST contain the song of the workspace, and opening it MUST give its current notes, sections and locks. The session MUST remember the revision at which it was opened.
- **FR-003**: `song.propose` on the song server MUST accept a session id and a candidate id in place of the score. The base revision stays required.
- **FR-004**: The music that is stored MUST be that of the candidate, with the same content hash as the same music sent as text.
- **FR-005**: A proposal by id MUST be refused with `ws.service.stale` unless the revision at which the song was opened, the base revision of the call and the current revision of the song are the same.
- **FR-006**: Locks, leave to propose, read-only state and approval MUST be checked by the same steps as for a proposal by text.
- **FR-007**: Each wrong input MUST be refused with its own code: unknown id, discarded id, id of another session, id of other music, both inputs, neither input, half of the pair of session and candidate. A refusal MUST store nothing.
  The refusals are tried in this order: read-only server, combination of inputs, session, candidate, other music, stale, locks. A discarded id is remembered while its session is open (the last 256).
- **FR-008**: Calls with score text MUST give the same answers as before.
- **FR-009**: The tools that the AI roles inside the studio see MUST stay unchanged, in wording and in fields.
- **FR-010**: `workspace.revise_song` MUST stay unchanged.

### Key Entities

- **Session**: private memory of one assistant connection; holds opened projects and candidates; gone when it closes.
- **Candidate**: a changed song in a session, with the opened project it came from.
- **Start revision**: the revision of the song at which it was opened in the session.
- **Proposal**: a version on a draft branch of the song, waiting for the person.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the tested chain, 100% of the notes of the approved version equal those of the kept candidate, and no score text is sent by the assistant.
- **SC-002**: All 7 wrong inputs of FR-007, the 2 stale cases and the locked case are refused, with 0 new branches and 0 new versions.
- **SC-003**: All existing tests of the song tools pass without a change of their expected answers. The recorded list of tools (names, fields, wording) is renewed for the one entry that changes.
- **SC-004**: Each of the 5 planted faults of AC-1 to AC-4 is caught by the test.

## Assumptions

- The person's leave to propose (`--grant-propose`) also covers the candidates in the session. Without it, the session can read and preview, and keeping a candidate is refused as before.
- A proposal by id carries the music, not a changed plan, as a proposal by text does.
- `workspace.revise_song` by candidate id is not part of this feature. The ledger allows it only as a second step; it works on songs that live in the session, which are committed there and need no score text.
- MG-3561 (locked bars) supplies the lock rules. No grammar and no stored format changes.
- The file server `midigenesis_mcp` stays as it is.
