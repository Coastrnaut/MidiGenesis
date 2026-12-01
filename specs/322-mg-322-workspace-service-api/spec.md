# Feature Specification: MG-322 Workspace service API

**Feature Branch**: `worktree-agent-a96623e3bc1ab1894` (spec directory `322-mg-322-workspace-service-api`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-322 Workspace service API: Provide open, create, read snapshot, stage, commit, branch, history and checkpoint interfaces. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: CLI, GUI and MCP use shared command contracts; no direct GUI database writes. Preserve existing functionality and approved Round 3 decisions."

**Sequencing divergence**: Executed after MG-321 and ahead of the research phase MG-302..MG-316 (autocreator.md
section 7, P0 contracts first). No dependency on MG-302..MG-316 outputs. Design basis: ADR R3-0001
(docs/round3/adr/0001-workspace.md), sections "Decision", "Ownership of musical state" and "Commit path".

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults chosen under the owner's standing instruction, not owner approvals. No
owner blocker found.

- Q: How does the service know who is calling (person, assistant, system)? → A: The host binds the caller when it
  executes a command (command line and studio bind "user", the assistant tool server binds "agent:<role>"); any caller
  field inside the command payload is ignored, so an assistant cannot claim to be the person.
- Q: Where is the stale check performed - before or inside the storage transaction? → A: Inside the write transaction
  (re-read the branch head, compare the token, write); staging repeats the check only as a preview and never reserves
  the head.
- Q: What does a change carry - a patch or the full proposed version? → A: The full proposed version content (score,
  plan state, constraints); the command contract also offers a "score" shorthand that applies the score as a manual
  edit to the base version (an attached plan becomes detached with the given reason, never silently recompiled).
- Q: How is "CLI, GUI and MCP use shared command contracts" demonstrated before the studio and CLI are migrated
  (MG-327 and later)? → A: A core test executes the same command documents through three host bindings (cli, gui,
  mcp) over one service and compares results; an architecture check scans GUI, CLI and MCP sources for direct
  database access. Actual front-end wiring is a later feature.
- Q: What happens to mutations on storage opened read-only? → A: Refused with `ws.service.read_only` before any
  validation side effect; reads keep working.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One song, one authority (Priority: P1)

A musician creates a song workspace, edits it in the studio, and later inspects or changes the same song from the
command line or lets an assistant read it. Every one of these front ends sees the same current version and changes it
the same way; none of them keeps its own private copy that could silently overwrite another.

**Why this priority**: Competing mutable copies are the stale-overwrite class the Round 3 workspace exists to remove.

**Independent Test**: Create a workspace, read the current version, submit a change through each front-end binding
(command line, studio, assistant) using the one shared command format, and observe a single linear history.

**Acceptance Scenarios**:

1. **Given** a new workspace, **When** it is created, **Then** it has a stable identity, a main branch and an initial
   empty version that can be read back.
2. **Given** the current version, **When** a change prepared against it is committed, **Then** a new version exists,
   the branch moves to it and its predecessor is recorded.
3. **Given** the same command sent by the command line, the studio and an assistant, **When** executed, **Then** all
   three use the same command format and results, differing only in the caller identity bound by the host.

---

### User Story 2 - No stale overwrite, no locked edits (Priority: P1)

Two editors (a person and an assistant, or two windows) prepare changes against the same version. The first commit
wins; the second is refused as stale and must be prepared again against the new version. Locked material can never be
changed by an ordinary edit, and an assistant can never change locks or commit to the accepted main line by itself.

**Independent Test**: Commit two changes against the same base version: the second is refused with a stale error and
the history holds exactly one new version. Submit a change touching a locked note: refused, nothing stored.

**Acceptance Scenarios**:

1. **Given** two changes against the same version, **When** both are committed, **Then** exactly one succeeds and the
   other reports "stale" naming the current version.
2. **Given** a locked track, note, chord or section, **When** an ordinary change alters it, **Then** the change is
   refused and nothing is stored.
3. **Given** an assistant caller, **When** it commits to the main branch or changes locks, **Then** it is refused;
   it may commit to a draft branch, and a person approves into main.

---

### User Story 3 - Preview before commit (Priority: P2)

Before committing, a front end can stage a change: the service validates it against the current version, locks and
constraints, and reports what would be stored (projected content hash, whether it is a no-op), without storing
anything.

**Acceptance Scenarios**:

1. **Given** a valid change, **When** staged, **Then** the result describes it and the history is unchanged.
2. **Given** an invalid or stale change, **When** staged, **Then** the same typed error a commit would give is reported.

---

### User Story 4 - Branches, history and restore (Priority: P2)

The musician forks an alternative branch from any version, reviews the history of a branch newest first, and restores
an earlier version as a new version (undo never rewrites history).

**Acceptance Scenarios**:

1. **Given** a version, **When** a branch is created from it, **Then** the branch starts at that version and commits
   to it do not move main.
2. **Given** several commits, **When** history is listed, **Then** versions appear newest first with author, reason,
   sequence and parents, and the list is bounded by a caller limit.
3. **Given** an earlier version, **When** restored, **Then** a new version with that content is appended; nothing is
   deleted.

---

### User Story 5 - Checkpoints of unsaved drafts (Priority: P3)

The studio periodically checkpoints the current branch head together with the unsaved MGL source draft, so that the
draft can be recovered after a crash; the draft never becomes the accepted plan by being checkpointed.

**Acceptance Scenarios**:

1. **Given** an unsaved draft, **When** checkpointed, **Then** the latest checkpoint of the branch returns the draft
   bytes and the head version it was taken at; the accepted plan is unchanged.

### Edge Cases

- Opening storage that holds no workspace, or holds one written by a newer schema: typed refusal, nothing written.
- Unknown branch, unknown version, malformed identifiers or tokens: typed errors, never a crash.
- Committing content identical to the head: allowed only as an explicit no-op report from staging; commit stores a new
  version only when content changed (restore/merge excepted) - see FR-009.
- Stored data that no longer matches its content hash: reading the snapshot reports corruption, never altered music.
- Oversized author/reason/scope text, empty author: refused with a typed error.
- A read-only workspace (second instance, MG-325): every mutation refused with a typed read-only error.
- Merge parents that do not exist: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The service MUST create a workspace with a stable identity, title, a `main` branch and an initial empty
  version (sequence 1), and MUST open an existing workspace, refusing storage without a workspace record.
- **FR-002**: Reading a snapshot of a branch MUST return the branch, the head version identifier, its revision token
  (sequence plus content hash) and the fully verified version content (score, plan state, constraints, locks).
- **FR-003**: Every change MUST name the revision token it was prepared against; a commit whose token is not the
  branch's current head token MUST be refused as stale (`ws.service.stale`) and store nothing (compare-and-commit);
  the comparison happens inside the write transaction.
- **FR-004**: One commit path MUST serve manual edits, lock changes, MGL compiles, undo/redo/restore, agent patches,
  merges and approvals; the kind is recorded with the version.
- **FR-005**: Locks MUST be checked before every mutation: changes altering locked material are refused
  (`ws.service.locked`); only a person's explicit lock change may lock or unlock material.
- **FR-006**: Assistant (agent) callers MUST NOT commit to the main branch, change locks or approve
  (`ws.service.not_permitted`); system callers MUST NOT approve. Caller identity is bound by the host, never taken
  from the command payload.
- **FR-007**: Staging MUST run every validation a commit runs and report the projected content hash and no-op status
  without storing anything.
- **FR-008**: A commit MUST atomically store the version content, the version record with parents, the branch head
  move and a committed event; on any failure nothing is visible.
- **FR-009**: A commit whose content equals the head content MUST be refused as a no-op (`ws.service.noop`) unless its
  kind is restore, undo, redo or merge.
- **FR-010**: Branches MUST be creatable from any existing version with a unique name; branch listing MUST return
  every branch with its head.
- **FR-011**: History MUST list a branch's versions newest first along first parents, bounded by a limit (1..1000).
- **FR-012**: Restore MUST append the content of an earlier version as a new version; nothing is rewritten or deleted.
- **FR-013**: Checkpoints MUST record the branch head, the reason (timer, stage, close, manual) and an optional unsaved
  draft stored separately from the accepted plan; the latest checkpoint of a branch MUST be retrievable.
- **FR-014**: A single shared command contract (JSON request/response with a schema identifier) MUST expose every
  operation above to the command line, the studio and the assistant tool server; responses carry either a result or a
  typed error code and message. A change carries the full proposed content or a score shorthand applied as a manual
  edit (attached plan becomes detached). The caller identity is bound by the host executing the command.
- **FR-015**: The studio and other front ends MUST NOT write the workspace database directly; only the storage adapter
  may contain database access, enforced by an automated architecture check.
- **FR-016**: The service contract MUST be usable without the GUI toolkit or network (core library), with a storage
  port that the database adapter (MG-323) implements and an in-memory reference implementation for tests.
- **FR-017**: Read-only storage MUST refuse every mutation with `ws.service.read_only` while snapshots and history stay
  readable.
- **FR-018**: Records and events MUST NOT contain credentials, API keys, account e-mail or personal paths; event
  payloads hold only ids, kinds, sequences and caller labels.

### Non-Goals

- Keyboard access and visible UI: this feature has no UI; studio features (MG-327 onward) own accessibility.
- Durability guarantees beyond the port's atomicity: real fsync/WAL durability is MG-323's evidence.

- Persistent database adapter (MG-323), writer thread queue (MG-324), project lock files (MG-325), published read
  models (MG-326), studio integration (MG-327) and three-way merge content resolution: later features.
- Sessions, tasks, attempts, candidates and decisions persistence (later orchestration features).

### Key Entities

- **Workspace**: identity, title, creation time, schema version.
- **Branch**: identity, unique name, kind (main, draft, alternative), head version, fork point.
- **Version (revision)**: identity, global sequence, branch, content hashes, author, reason, scope, kind, parents.
- **Snapshot**: immutable view of a branch head: version, token and verified content.
- **Change request / staged change**: base token, proposed content, kind, author, reason, scope, extra parents.
- **Checkpoint**: branch, head version, reason, optional draft, time.
- **Command**: name, parameters, caller (host-bound), result or typed error.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of concurrent conflicting commits in tests leave exactly one new version and refuse the rest as stale.
- **SC-002**: 0 changes to locked material and 0 assistant commits to main are stored across the negative test matrix.
- **SC-003**: The same command document produces identical results through all three front-end bindings except for
  permission outcomes that depend on caller identity.
- **SC-004**: The architecture check finds 0 database access sites outside the storage adapter.
- **SC-005**: Every operation runs in the core-only build (no GUI toolkit, no network).

## Assumptions

- Revision sequences are global to the workspace (unique per MG-319 schema), not per branch.
- The change kind is recorded in the committed event payload (the MG-319 revisions table has no kind column).
- No-op refusal (FR-009) is a reversible default to keep history meaningful.
