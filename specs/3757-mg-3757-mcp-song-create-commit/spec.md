# Feature Specification: MCP creates, revises and commits the song being written, by id

**Feature Branch**: `feat/mg-3743-3763-genre-gen`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-3757 (Music suggestion MS-27, P1, finding S3 of the writing test drive of build f720663c14; owner
decision 306; predecessor MG-3714). Scope: MCP tools create a song, open it, apply a revision and commit it, addressed by
opaque ids with no paths; role tasks stay propose-only and commits go through the song workspace service's validated
atomic commit.

## Background

Over MCP an assistant can open listed MGL projects read-only, make temporary candidates and compile MGL text into a
candidate, but it cannot keep a song it is writing: there is no way to create a song, apply a revision to it and commit
that revision so the next read shows it. Committing today exists only for a song workspace the host binds at launch, and
only the person approves there. Music (S3) needs the assistant's own song in progress to have versions.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Which capabilities do the tools need? → A: create, revise and commit need `candidate.write` (launch-grantable);
  open needs `score.read`; all need `workspace.session`. No new capability is added (FR-001..FR-005).
- Q: What makes a session "role-scoped"? → A: any host restriction set on the session (MG-196 `restrictSession`); such
  a session may create, open and revise, and its commit is refused (FR-005).
- Q: Which branch do commits go to? → A: the song's writing branch (a draft branch named `writing`), as the
  assistant's `agent_patch` versions; the song's main branch keeps the service's empty first version and is never
  changed by these tools (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Create, revise and commit a song by id (Priority: P1)

An assistant in a workspace session sends a brief (MGL plan text) and gets back an opaque song id and its first revision
token. It applies a revision (an MGL transaction) against that token, getting a proposal id; it commits the proposal;
opening the song again shows the committed revision and its content.

**Why this priority**: S3; the whole feature.

**Independent Test**: an MCP script over stdio with a planted brief (two tracks, four bars) and a planted transaction
(add one note).

**Acceptance Scenarios**:

1. **Given** an open session, **When** the brief is sent to the create tool, **Then** the result has a song id
   (`g_` + 32 lowercase hex), a revision token and the song summary (tracks and note counts) (AC-1).
2. **Given** that song, **When** the transaction is applied against the token, **Then** a proposal id and the diff are
   returned and the song itself is unchanged (opening it shows the first revision).
3. **Given** the proposal, **When** it is committed against the same token, **Then** the result names a new revision
   token, and opening the song shows that token and one more note (AC-1).
4. **Given** a commit against a token that is no longer the song's head, **When** sent, **Then** it is refused as stale
   and nothing changes.

### User Story 2 - No paths anywhere (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the four new tools, **When** their input and output schemas are read, **Then** no property names or
   describes a file, path, directory or root, and no result of the AC-1 run contains the server's root path or a path
   separator followed by a drive or root (AC-2).

### User Story 3 - Role-scoped sessions only propose (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a session restricted by the host to a role's capabilities, **When** it creates a song and applies a
   revision, **Then** it gets a proposal; **When** it commits, **Then** the commit is refused with
   `mcp.workspace.propose_only` and the song keeps its revision (AC-3).

### Edge Cases

- Unknown session, song or proposal ids: refused with the existing unknown-id codes; nothing changes.
- A brief that does not parse or compile: refused with the first error code; no song is created.
- A transaction that touches locked material: refused by the transaction's lock check; no proposal is stored.
- A proposal that changes nothing: the commit is refused (no-op) and stores nothing.
- Limits: songs count against the session's open-project limit; proposals against its candidate limit.
- Closing the session removes its songs (nothing is written to disk, as for every workspace session).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A create tool MUST take a session id, a title and the brief (MGL text), compile it, create the song in
  session memory through the song workspace service and commit the compiled brief as the song's first written revision;
  it returns the song id, revision token and summary.
- **FR-002**: An open tool MUST return a song's head revision token, its plan text and summary.
- **FR-003**: A revise tool MUST apply an MGL transaction to the song's head (locks enforced), validate it with the
  service's stage step and keep the result as a proposal (`q_` + 32 lowercase hex) without changing the song.
- **FR-004**: A commit tool MUST commit a proposal through the service's validated atomic commit against the given
  revision token; stale tokens, no-op proposals and any service refusal store nothing.
- **FR-005**: The commit tool MUST refuse sessions the host restricted (role-scoped) with `mcp.workspace.propose_only`.
- **FR-006**: No tool MUST accept or return a file-system path; songs live in session memory only.
- **FR-007**: The assistant's versions MUST be recorded as an assistant's changes (never as the person's) on the song's
  writing branch; the person's main branch is never changed by these tools.

### Key Entities

- **Session song**: song id, title, in-memory song workspace, writing branch, proposals.
- **Proposal**: proposal id, base token, proposed revision content, diff summary.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted run, create, revise, commit and reopen all succeed and the reopened note count is the
  brief's count + 1.
- **SC-002**: 0 of the new tools' schema properties name a path; 0 results of the run contain a path.
- **SC-003**: 100% of commits from a restricted session are refused and leave the head unchanged.
- **SC-004**: A stale commit is refused in 100% of planted cases.

## Assumptions

- "Brief" is MGL plan text (the song's written brief); a natural-language brief is compiled into MGL by the assistant
  before the call. A prompt-to-song path can be a later id.
- Songs live for the session, like every MCP workspace session object (MG-185: nothing is written to disk). Keeping a
  session song in a person's library is a studio action outside this id.
- The four tools are named `workspace.create_song`, `workspace.open_song`, `workspace.revise_song` and
  `workspace.commit_song` (the `song.*` names belong to the host-bound song workspace).
