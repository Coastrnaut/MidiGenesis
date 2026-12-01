# Feature Specification: MG-332 CLI bridge

**Feature Branch**: `worktree-agent-a54e08f268e5d07b4` (spec directory `332-mg-332-cli-bridge`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-332 CLI bridge: Enable inspect, export, validate and safe workspace commands from native CLI. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Preserve old CLI and Qt-free core; separate storage executable if needed. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 ("If storage requires Qt, maintain legacy Qt-free CLI and add a separate
workspace-enabled target rather than quietly break the architecture"; "accessible by GUI/CLI/MCP through shared
contracts"; "Project database is authoritative; MIDI, JSON and WAV exports are derivatives"); ADR R3-0001 decision B
(storage adapter needs Qt Core + Qt Sql, so command-line workspace access is a separate workspace-enabled target);
MG-322 shared command contract (`mg.workspace.command/1`, the host binds the caller); MG-325 project lock; MG-331
song-workspace MCP tools registered only by a host that binds a workspace.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Which shared commands may the `command` entry point run, and which need the project lock? → A: All
  `mg.workspace.command/1` commands; read commands (workspace.info, branch.list, snapshot.read, change.stage,
  history.list, checkpoint.latest) run on a read-only open without the lock; write commands (branch.create,
  change.commit, revision.restore, checkpoint.create) take the lock first and are refused when it is held.
- Q: What happens when a read-only open is impossible (for example the database needs recovery)? → A: The command is
  refused with an actionable message (open it in the studio or run with the lock); it never silently falls back to a
  writable open.
- Q: How is an export written so a failure never leaves a half-written target? → A: Bytes are written to a temporary
  sibling file and renamed onto the target only after a complete write; the explicit option is `--overwrite`.
- Q: How does a request reach the `command` entry point? → A: `--request FILE` or `--request -` (standard input),
  at most 1 MiB; the response is printed on standard output.
- Q: Is the workspace MCP host part of this feature? → A: Yes, as P3: a separate local stdio program bound to one
  workspace directory; the candidate-write grant is given only by an explicit launch option (`--grant-propose`),
  and it takes the project lock only when that grant is given (read-only otherwise).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Inspect a song workspace from the command line (Priority: P1)

A musician or a script points the workspace command line at a song workspace directory and sees what it holds: the
workspace identity and title, schema version, branches with their heads, the latest committed version and its time,
whether another session is currently editing it, and the recent history of a branch. Inspecting never changes the
workspace and works while the studio has the project open.

**Why this priority**: Reading a project without the studio is the minimum useful bridge, and it must be safe while
another session edits.

**Independent Test**: Create a workspace with two versions on main and one draft branch; run info and history; compare
the printed identity, branch heads and version list with what the workspace service reports; the database file bytes
and the lock file are unchanged after the commands, also while another process holds the project lock.

**Acceptance Scenarios**:

1. **Given** a workspace with versions, **When** info runs, **Then** it reports workspace id, title, schema version,
   branches with head revision ids and the newest version's sequence, author and UTC time, and exits 0.
2. **Given** a workspace held by another session, **When** info or history runs, **Then** it succeeds, says the
   project is in use by another session, and takes no lock.
3. **Given** a directory that is not a workspace, **When** info runs, **Then** it exits with the I/O or parse code and
   one sentence saying what is wrong and what to do; nothing is created.
4. **Given** `--json`, **When** info or history runs, **Then** the output is one machine-readable document.

---

### User Story 2 - Validate a workspace (Priority: P1)

Before sharing, backing up or after a crash, the musician checks that the workspace is intact: the database passes its
integrity and foreign-key checks, every stored object matches its hash, and every branch head decodes into a valid
version. Validation reports each problem and exits non-zero when any exists; it never repairs or changes anything.

**Why this priority**: A trustworthy check is needed before any recovery or export decision.

**Independent Test**: Validate a clean workspace (exit 0, "no problems"); damage a copy (overwrite bytes of a stored
object or truncate the file) and validate the copy (non-zero exit, problem listed); the original stays valid.

**Acceptance Scenarios**:

1. **Given** a clean workspace, **When** validate runs, **Then** it exits 0 and reports the number of branches and
   versions checked.
2. **Given** a damaged copy, **When** validate runs, **Then** it exits with the validation code and lists the
   problems, and the damaged file is not modified by the check.

---

### User Story 3 - Export a version as a derivative file (Priority: P1)

The musician exports the head of a branch, or a specific version, to a standard MIDI file, a v1 `.mgproj` score
snapshot or the version's canonical JSON. The export is a derivative written to a path outside the workspace
directory; an existing file is never overwritten unless the musician asks for it explicitly.

**Why this priority**: Getting music out of the authoritative store for DAWs and the legacy tools is the main
everyday command-line use.

**Independent Test**: Export main to MIDI and `.mgproj`; reload the `.mgproj` with the legacy loader and compare its
score hash with the version's score hash; repeat the export to the same path and see it refused; repeat with the
explicit overwrite option and see it succeed; exporting into the workspace directory is refused.

**Acceptance Scenarios**:

1. **Given** a branch head, **When** export to `.mgproj` runs, **Then** the written file loads with the legacy loader
   to a score whose canonical hash equals the version's score hash.
2. **Given** an existing target file, **When** export runs without the overwrite option, **Then** it is refused and
   the file is unchanged.
3. **Given** a target inside the workspace directory, **When** export runs, **Then** it is refused.
4. **Given** an unknown branch or version id, **When** export runs, **Then** it is refused with the service error.

---

### User Story 4 - Run the shared workspace commands as the person (Priority: P2)

A script creates a new workspace, creates a branch, stages or commits a change, restores a version or records a
checkpoint through the same request/response format the studio and assistant host use, acting as the person. Writes
are made only when this command line holds the project lock; when the studio or another session holds it, writes are
refused with a message that names the holder and says to close it or retry, and nothing is written.

**Why this priority**: Automation needs the same single commit path as the studio, never a side door into the
database.

**Independent Test**: Create a workspace; run branch.create and change.commit requests; read history and see the new
version authored by "user"; hold the lock from a second handle and repeat a write: refused, history unchanged; a
request claiming another actor is still recorded as "user"; a stale base token is refused.

**Acceptance Scenarios**:

1. **Given** a free lock, **When** a commit request with the current token runs, **Then** one new version is stored
   with author "user" and the lock is released when the command exits.
2. **Given** the lock held by another session, **When** a write command runs, **Then** it exits with the refused code,
   names the holder and stores nothing.
3. **Given** a request payload that names an actor or caller, **When** it runs, **Then** the actor is ignored.
4. **Given** create on an existing non-empty directory, **When** it runs, **Then** it is refused and nothing in the
   directory changes.

---

### User Story 5 - Assistant access to a song workspace over local MCP (Priority: P3)

An external assistant host launches a workspace-enabled local stdio MCP server bound to one workspace directory. The
server offers the song read tools and, only when the person grants it at launch, the propose tool; it never offers
approval, merge, lock or main-branch writes.

**Why this priority**: MG-331 added the tools but no executable hosts them; useful but not required for the CLI.

**Independent Test**: Launch the server on a workspace, list tools (song tools present), call song.info; without the
propose grant song.propose is refused; the legacy MCP server's tool list is unchanged.

**Acceptance Scenarios**:

1. **Given** a workspace, **When** the server lists tools, **Then** the song read tools are present and no approve or
   commit-to-main tool exists.
2. **Given** no candidate-write grant, **When** song.propose is called, **Then** it is refused and nothing is stored.

### Edge Cases

- Path is a file, missing, or a directory without a workspace database: refused, nothing created (except `create`).
- Workspace created by a newer schema: refused with "upgrade MidiGenesis" guidance.
- Database busy beyond the timeout: refused as retryable.
- Read-only media or a read-only open: writes refused with the read-only error.
- Export target directory missing: refused (no directory creation outside an explicit option).
- Output path with the workspace directory as an ancestor: refused.
- Request JSON malformed or over the size bound: parse error, nothing executed.
- History limit outside 1..1000: refused by the service.
- Read-only open impossible: refused with guidance; no writable fallback.
- Export interrupted: the target is untouched (temporary sibling removed).
- Request over 1 MiB: refused before parsing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The existing command-line program and the existing MCP server MUST keep their commands, output and exit
  codes, and MUST keep depending only on the music core (no storage or GUI framework).
- **FR-002**: Workspace access from the command line MUST be a separate workspace-enabled program that uses only the
  music core and the workspace storage adapter (no GUI, network or provider code).
- **FR-003**: `info` MUST report workspace id, title, schema version, branches (name, kind, head id), the newest
  version (sequence, id, author, UTC time), and whether another session holds the project lock.
- **FR-004**: `history` MUST list a branch's versions newest first with sequence, id, author, reason and time, with a
  bounded limit.
- **FR-005**: `validate` MUST run database integrity, foreign-key and stored-object hash checks and decode every branch
  head, list every problem and exit 0 only when none exist.
- **FR-006**: `export` MUST write a branch head or a named version as MIDI, v1 `.mgproj` or canonical JSON; MUST refuse
  existing targets unless an explicit overwrite option is given; MUST refuse targets inside the workspace directory.
- **FR-007**: Inspect, validate and export MUST open the workspace without the project lock and without modifying the
  database or lock file.
- **FR-008**: `create` MUST create a new workspace only in a missing or empty directory.
- **FR-009**: A `command` entry point MUST execute any `mg.workspace.command/1` request through the shared contract
  with the caller bound as the person; writes MUST require the project lock and MUST be refused, with the holder named,
  when another session holds it.
- **FR-010**: Every refusal MUST print one actionable sentence (what failed, what is safe, what to do) and exit with a
  documented code; `--json` output MUST carry the same error code.
- **FR-011**: Output and errors MUST NOT contain credentials, account e-mail or user-profile paths beyond the paths the
  user passed.
- **FR-012**: The program MUST make no network connection.
- **FR-013** (P3): A workspace-enabled local stdio MCP program binds one workspace and registers the song tools; the
  propose grant MUST be off unless given by an explicit launch option, and without it the program MUST NOT take the
  project lock.
- **FR-014**: `command` requests MUST be read from a file or standard input, bounded to 1 MiB; read commands run on a
  read-only open, write commands require the project lock.
- **FR-015**: Exports MUST be written to a temporary sibling and renamed onto the target only after a complete write.

### Key Entities

- **Workspace directory**: the authoritative song store (database and lock file); never written by inspect, validate
  or export.
- **Derivative export**: a file produced from one committed version; never a second master.
- **Command request/response**: the shared `mg.workspace.command/1` JSON documents.
- **Lock holder description**: the diagnostic description of the session holding the project lock.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the legacy command-line regression tests and MCP tests pass unchanged.
- **SC-002**: Inspect, validate and export leave the workspace database and lock file byte-identical in 100% of tests,
  including while another session holds the lock.
- **SC-003**: A `.mgproj` export reloads to a score with the identical canonical hash in 100% of tested versions.
- **SC-004**: 100% of write attempts while another session holds the lock are refused with zero stored changes.
- **SC-005**: Every damaged-copy fixture is reported by validate with a non-zero exit.
- **SC-006**: The workspace-enabled programs make zero network connections and depend on no GUI library (checked by
  the build's dependency guard).

## Assumptions

- The SQLite adapter (MG-323), project lock (MG-325), command contract (MG-322) and MCP song tools (MG-331) are the
  only storage, lock and assistant paths; this feature adds front ends, not a second authority.
- Exit codes extend the legacy CLI's (0 ok, 2 usage, 3 I/O, 4 parse, 5 validation, 6 export) with 7 = refused
  (stale, locked, read-only, held by another session, busy).
- WAV export stays with the legacy CLI (it reads `.mgproj`); the workspace program exports `.mgproj` that the legacy
  render command accepts.
- Non-goals: archive (`.mgarchive`) export/import, legacy import (MG-333), library indexing (MG-334), health and
  disk-space reporting (MG-335), repair of damaged workspaces.
