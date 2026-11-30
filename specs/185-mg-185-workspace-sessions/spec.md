# Feature Specification: MG-185 Workspace sessions

**Feature Branch**: `worktree-agent-a5acff6114b76b712` (spec directory `185-mg-185-workspace-sessions`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-185 Workspace sessions: Expose opaque project IDs and revisions, allowed roots and temporary candidate storage. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No arbitrary absolute path access or cross-session mutation. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: Where are candidates stored? → A: In server memory only, per session, discarded on `workspace.close_session` or process
  exit. "Temporary candidate storage" never touches disk in this feature (no temp files), which also guarantees the file count is
  unchanged. Writing a candidate back to a project is MG-194 (approval) territory.
- Q: What do identifiers look like and how are they generated? → A: `s_`, `p_`, `c_` + 32 lowercase hex characters (128 bits)
  from the operating system's random source (`std::random_device`, cryptographically secure on MSVC); schema patterns
  `^s_[0-9a-f]{32}$`, `^p_…$`, `^c_…$` (length 34) reject anything else before a handler runs.
- Q: Which files count as projects and how far does listing go? → A: Regular `*.mgl` files (text or JSON MGL) up to 4 directory
  levels below a root (files at depth ≤ 4), at most 500 per listing (`truncated: true` beyond), sorted by root then name;
  symbolic links and junctions are neither listed nor followed (canonical path must stay inside the root).
- Q: What are the limits? → A: 8 sessions, 16 open projects and 32 candidates per session, project files ≤ 1 MiB, compile budget
  200 000 notes; refusals use typed codes `mcp.workspace.too_many_sessions|too_many_projects|too_many_candidates|too_large`.
- Q: How are roots configured and named in results? → A: `midigenesis_mcp --root DIR` (repeatable) from the user's client
  configuration; invalid roots stop the server with exit 2 and a stderr message. Results name roots as `r1`, `r2`, … with only the
  root folder's final name (e.g. `SongsA`), never the absolute path.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Work on my projects without exposing my disk (Priority: P1)

A user lets Claude work on MidiGenesis projects through the tool server. They choose which folders (allowed roots) the server may
see when they configure it. Claude then opens a session, lists the projects in those folders and opens one, always referring to
projects by opaque identifiers — never by file paths — and sees each project's revision so later edits can be checked against it.

**Why this priority**: Tools that accept paths would let a prompt-injected model read arbitrary files (threat T04); opaque
identifiers scoped to user-chosen roots remove that capability by design.

**Independent Test**: Configure two roots with projects plus a private folder outside them; list and open projects; attempt to
open absolute paths, relative traversals, UNC paths and fabricated identifiers; inspect every tool result for absolute paths.

**Acceptance Scenarios**:

1. **Given** configured roots, **When** a session lists projects, **Then** each project appears with an opaque identifier, its
   root and a root-relative name only.
2. **Given** any path-like value (absolute, relative with "..", UNC, URL) in place of an identifier, **Then** the call is refused
   before any file is touched.
3. **Given** a listed project, **When** it is opened, **Then** the session holds its plan and score in memory and reports its
   revision; the project file is never written.
4. **Given** a root that is relative, missing, a file, a network share or a whole drive, **Then** the server refuses to start with
   that configuration.

---

### User Story 2 - Try changes as temporary candidates (Priority: P1)

Claude proposes musical changes as candidates: each candidate is the result of applying a transactional change to an opened
project (or to an earlier candidate) in memory, with locks respected and the base revision checked. Candidates can be listed and
discarded and disappear when the session closes; nothing is written to disk.

**Why this priority**: "Temporary candidate storage" is part of the feature scope; later features (MG-186+) build editing and
approval on it.

**Independent Test**: Create, chain, list and discard candidates; attempt changes on locked material and with a stale revision;
confirm the opened project, its file and the file count on disk are unchanged.

**Acceptance Scenarios**:

1. **Given** an opened project at revision R, **When** a valid change based on R is applied, **Then** a candidate with a new
   revision and a change summary is stored, and the project stays at R.
2. **Given** a change touching locked chords, tracks, sections or notes, or based on an old revision, **Then** it is refused with
   the transaction's typed reason and no candidate is stored.
3. **Given** the candidate limit is reached, **Then** further candidates are refused until some are discarded.

---

### User Story 3 - Sessions are isolated (Priority: P1)

Two conversations (sessions) using the same server must not see or change each other's projects or candidates.

**Independent Test**: Open sessions A and B over the same roots; use A's identifiers from B for open, change, chain and discard;
close A and confirm B is unaffected.

**Acceptance Scenarios**:

1. **Given** sessions A and B, **Then** the same file has different project identifiers in A and B.
2. **Given** A's project or candidate identifiers, **When** used in B, **Then** every operation is refused as unknown.
3. **Given** A is closed, **Then** A's identifiers no longer work and B continues unchanged.

### Edge Cases

- A listed file is replaced by a link to a file outside the roots before it is opened: refused at open time.
- Links and junctions inside a root pointing outside are never followed or listed.
- Very deep folder trees: listing stops at a fixed depth; large folders: listing is capped and reports truncation.
- Projects that fail to parse or compile are reported with a typed error, not a crash.
- Oversized project files (over 1 MiB) are refused.
- No roots configured: sessions work but list no projects.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Allowed roots MUST be fixed when the server starts (user configuration) and MUST be absolute, existing, local
  directories that are not a whole drive; duplicates are merged.
- **FR-002**: Tools MUST NOT accept file-system paths; projects, sessions and candidates MUST be addressed by opaque random
  identifiers whose format is enforced by the tool input schemas.
- **FR-003**: Project identifiers MUST be minted per session; listing the same file twice in one session MUST return the same
  identifier, and other sessions MUST get different identifiers.
- **FR-004**: Tool results MUST name projects only by identifier, root identifier and root-relative name; no absolute path MAY
  appear in any result or error.
- **FR-005**: Opening a project MUST re-verify that the file is still inside a root (no links), bounded in size, and MUST read
  it without writing; the session keeps plan, score and revision in memory.
- **FR-006**: Candidates MUST be produced only through the existing transactional change mechanism (locks enforced, base revision
  checked, all-or-nothing) on in-memory copies; they MUST never be written to disk.
- **FR-007**: A session MUST NOT read, change or discard another session's projects or candidates; closing a session MUST discard
  its state.
- **FR-008**: Sessions, open projects and candidates MUST be bounded (counts) with typed refusals when limits are reached.
- **FR-009**: The tool server MUST expose session, listing, open, candidate create/list/discard and close tools in the registry
  with correct side-effect classes, and accept repeatable root options at launch.

### Key Entities

- **Workspace**: allowed roots, limits, sessions.
- **Session**: opaque id, project index (id → root, relative name, server-side file), open projects, candidates.
- **Open project**: plan, compiled score, revision.
- **Candidate**: opaque id, project id, base revision, revision, change summary, in-memory project.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of at least 10 path-like identifier attempts are refused; 0 absolute paths appear in any tool output across the
  test sessions.
- **SC-002**: 100% of cross-session attempts (open, create, chain, discard, list after close) are refused; the other session's
  state is unchanged.
- **SC-003**: After candidate creation, chaining and discarding, the project files and the number of files on disk are unchanged.
- **SC-004**: Locked-material and stale-revision changes are refused 100% of the time; all existing tests remain green in Debug,
  Release and core-only builds.

## Non-goals

- No saving or exporting candidates to disk, no applying candidates to project files (MG-194 approval flow), no per-tool
  permission prompts (MG-196), no file watching.
- No inspection tools beyond the summary returned by open (MG-186).

## Assumptions

- MG-182..MG-184 exist; MGL transactions (MG-159) define locks and revisions.
- Session identifiers are bearer handles within one local stdio process (no authentication layer on stdio).
