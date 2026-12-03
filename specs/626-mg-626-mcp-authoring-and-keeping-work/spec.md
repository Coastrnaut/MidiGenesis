# Feature Specification: MCP authoring and keeping work

**Feature Branch**: `feat/mg-626-mcp-authoring` (spec dir `specs/626-mg-626-mcp-authoring-and-keeping-work`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-626 MCP authoring and keeping work: Add mgl.compile_candidate from MGL text, keep evolve_refine's best result as a candidate, document the transaction operations and export a candidate after explicit user approval or return it as an MGL/MIDI blob without a file write (research EP-7). Acceptance: An agent goes from MGL text to an approved, exported candidate over MCP in at most 4 calls with no path arguments and locks respected, with no shell or file tools; nothing is written without approval."

## Context and evidence

- Research EP-7 (`docs/lab/engineering-plan.md`) and MCP trial proposals P1-P3 (`docs/lab/mcp-trial.md`): an agent
  using only MCP tools could improve a song, but nothing it did could leave the session. `evolve.refine` results were
  previews only (no candidate, no transaction); there was no way to turn MGL text into a candidate; the valid
  transaction operations of `candidate.create` were not listed anywhere (the agent guessed `set_velocity` and was
  refused with `unknown operation`).
- Song-craft register row MG-626 (`docs/round5/research/song-craft-register.md`): tools need human confirmation and
  input validation (S525); tool-augmented music agents beat LLM-only answers (S1107, analysis only).
- Existing approval path: an assistant's candidate is stored on a draft branch of the durable song workspace
  (`song.propose`, MG-331) and only the person approves it in the studio (acceptance of the stored candidate as an
  `approval` version, MG-329/MG-388). No MCP tool approves, merges, changes locks or writes the main branch.
- Existing session tools (MG-185/194/195): projects and candidates addressed by opaque ids, nothing written to disk;
  `export.midi` returns a MIDI file as base64 under the export grant the person gives when starting the server.
- Predecessor MG-625 may not be recorded yet; this feature is built on disjoint files (divergence note in plan.md).

**Audience**: this is a developer- and agent-facing feature: its direct users are AI agents (such as Claude Code)
working through the MidiGenesis MCP tools, and the person who approves their work in the studio. In plain words: an
agent can now turn a written song plan into a version the person can review, keep the best result of an automatic
polish, learn which edit operations exist, and hand the person-approved song back as MIDI, without touching files and
without ever approving its own work. Tool names, error codes and limits below are the product's public tool contract,
not internal design.

## Clarifications

### Session 2026-12-03

Resolved autonomously (owner rule: routine reversible decisions use documented defaults; no invented approvals).

- Q: Which approval counts as the person's approval for an export? → A: Only the person's `approval` version in the
  song workspace (the studio's acceptance of the stored candidate) whose content hash equals the candidate's hash;
  agents have no approval tool. A test may simulate it through the service API and must label it as a simulation.
- Q: Is one compile tool used for both the session and the song workspace, or two tools? → A: One tool,
  `mgl.compile_candidate`; the target is chosen by the arguments: `session_id` (+ optional `project_id`) for a
  session candidate, `base_revision` (song revision token) for a song candidate. Giving both or neither is refused
  (`mcp.compile.target`).
- Q: How is the refinement's best kept without changing the read-only preview? → A: A sibling tool
  `evolve.refine_keep` with the same input as `evolve.refine` runs the same deterministic refinement and stores the
  best state (preview/apply split like `edit.preview`/`edit.apply`); `evolve.refine` is unchanged and stays read-only.
- Q: What does the song export return and when? → A: `song.export` returns canonical MGL text (when the approved
  version has an attached plan) and the Standard MIDI File as base64 with SHA-256 of each, `written_to_disk:false`;
  it needs the read grant only (the person's approval of that very version is the export consent). Before approval it
  is refused with `mcp.song.not_approved` and returns nothing.
- Q: What is the demonstrated 4-call journey? → A: `song.read` (token) → `mgl.compile_candidate` (draft candidate) →
  `song.export` (refused: not approved) → [test-simulated person approval through the service API] →
  `song.export` (blob). Four MCP calls, the refused call included; zero path arguments.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - From MGL text to an approved, exported song (Priority: P1)

An AI agent connected to the song-workspace MCP server writes an MGL plan as text. It reads the song's current
version, compiles the text into a candidate that waits for the person's approval, and, once the person has approved
it in the studio, receives the approved song back as MGL text and a Standard MIDI File in the tool result. The agent
never names a file or path, cannot approve anything itself and cannot change locked material.

**Why this priority**: it is the research acceptance (EP-7) and the reason agent work can leave the session at all.

**Independent Test**: drive the real MCP server over an in-memory song workspace: read, compile, export before
approval (refused, nothing returned), simulate the person's approval through the service API (labelled as a test),
export again (blob returned); count the calls.

**Acceptance Scenarios**:

1. **Given** a song workspace with a locked note and the candidate grant, **When** the agent calls read, compile with
   MGL text and the read token, then export after the person approved, **Then** the export returns MGL text and MIDI
   bytes equal to the approved version, within at most 4 MCP calls, and no call carried a path argument.
2. **Given** a compiled candidate the person has not approved, **When** the agent asks to export it, **Then** the
   call is refused as not approved, no content is returned and the main branch is unchanged.
3. **Given** MGL text that would change locked material, **When** the agent compiles it, **Then** the compile is
   refused as locked and nothing is stored.
4. **Given** a token older than the song head, **When** the agent compiles, **Then** it is refused as stale and
   nothing is stored.

---

### User Story 2 - Compile MGL text into a session candidate (Priority: P1)

An agent using the plain MCP server (project sessions over opaque ids) compiles MGL text into a temporary session
candidate, either over an opened project (whose locks are kept) or as a new song in the session, and then inspects,
evaluates, refines or exports it with the existing tools.

**Why this priority**: closes MCP trial P3 for whole-plan authoring; every other session tool works on candidates.

**Independent Test**: compile a fixture plan with and without a project id; check the candidate exists, its revision
is reproducible, and a plan changing a locked track is refused.

**Acceptance Scenarios**:

1. **Given** an open session, **When** the agent compiles valid MGL text with no project id, **Then** a new session
   project id and a candidate id are returned; the same text and seed give the same revision.
2. **Given** an opened project with a locked track, **When** the agent compiles text that changes that track,
   **Then** the compile is refused and no candidate is stored.
3. **Given** invalid MGL text, **When** compiled, **Then** the error names the first diagnostic (code, line) and
   nothing is stored.

---

### User Story 3 - Keep the best result of a refinement (Priority: P2)

An agent that ran a local refinement keeps its best state as a candidate (MCP trial P1), so it can compare, export or
hand it to the person, and can reproduce it from the same request.

**Independent Test**: run the keeping refinement with a fixed seed; the stored candidate's score equals the preview's
best; locked notes unchanged; repeat gives the same revision.

**Acceptance Scenarios**:

1. **Given** an opened project and the candidate grant, **When** the agent runs the keeping refinement, **Then** the
   report equals the preview report and a candidate id with its revision is returned.
2. **Given** no candidate grant, **When** the agent runs it, **Then** it is denied and nothing is stored; the preview
   tool still works read-only.

---

### User Story 4 - Know the transaction operations (Priority: P2)

An agent writing a transaction for `candidate.create` or the edit tools finds the valid operations and their fields
in the tool schema itself (MCP trial P3), instead of guessing.

**Independent Test**: the tool schemas list every operation name the transaction loader accepts and their fields; a
test compares the documented names with the loader.

**Acceptance Scenarios**:

1. **Given** the tool list, **When** the agent reads the input schemas of `candidate.create`, `edit.preview` and
   `edit.apply`, **Then** each names every transaction operation (`replace_motif`, `revise_chord`,
   `regenerate_phrase`, `adjust_track`) and their fields.
2. **Given** a transaction that uses one documented operation with its documented fields, **When** it is submitted,
   **Then** it is accepted.
3. **Given** a transaction with an operation name that is not documented (for example `set_velocity`), **When** it is
   submitted, **Then** it is refused and nothing is stored.

### Edge Cases

- Export of a candidate the person approved and later replaced: still allowed (the approval version exists);
  the export returns the approved content, verified by its hash.
- Export of a candidate whose hash does not match: refused (`hash`), nothing returned.
- Export larger than the result bound (180000 bytes of MIDI): refused as too large with a pointer to the studio.
- Plan that declares new locks: refused for an agent (only the person changes locks).
- Session limits: compile without a project id counts against the open-project limit; candidate storage full is
  refused with nothing stored.
- Read-only song workspace: compile refused as read-only.
- Extra arguments (path, actor, file, branch) refused by closed schemas.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer `mgl.compile_candidate`, which takes MGL text (at most 256 KiB) and either a
  session id (optionally with an opened project id) or a song-workspace revision token, and stores the compiled result
  as a candidate; it never takes a path or file name.
- **FR-002**: With a session target, the candidate is a temporary in-memory session candidate; with an opened project
  every locked track, note, chord and section of the project MUST be unchanged, else refused; without a project a new
  session-only project id (no file) is created.
- **FR-003**: With a song-workspace target, the candidate MUST be stored only on a new draft branch as the assistant's
  candidate prepared against the given token (stale, locked, lock-changing and read-only cases refused, nothing
  stored); the main branch never changes.
- **FR-004**: The system MUST offer `evolve.refine_keep`, which runs exactly the refinement of `evolve.refine` (same
  input) and stores its best state as a session candidate with a replay note; it needs the candidate grant;
  `evolve.refine` stays an unchanged read-only preview.
- **FR-012**: Giving both a session target and a song target to `mgl.compile_candidate`, or neither, MUST be refused
  (`mcp.compile.target`) with nothing stored.
- **FR-005**: The transaction input of `candidate.create`, `edit.preview` and `edit.apply` MUST document every
  operation name and its fields; a test MUST keep the documentation equal to the operations the loader accepts.
- **FR-006**: The system MUST offer `song.export` (song-workspace hosts only) that returns a candidate as canonical MGL text and a Standard MIDI
  File (base64 with SHA-256) in the tool result, only when the person has approved that candidate (an approval version
  by the person whose content hash equals the candidate's); otherwise refused with nothing returned.
- **FR-007**: No new tool writes a file, takes a path, approves, merges, changes locks or writes the main branch.
- **FR-008**: The session target returns content only through existing export tools (base64, no file write) under the
  export grant the person gives at launch.
- **FR-009**: Every new tool MUST have closed input schemas, opaque-id patterns and typed error codes.
- **FR-010**: The generated tool catalog and the MCP interop expected fixtures MUST be updated with the reason.
- **FR-011**: The in-app per-role tool subsets (MG-611) MUST NOT change.

### Non-functional Requirements

- **NFR-001**: Deterministic: the same text, seed and base give the same candidate revision.
- **NFR-002**: Core remains Qt-free and network-free; the song-workspace path runs in the Qt-free core tests.
- **NFR-003**: Results are bounded (256 KiB tool result, 180000-byte MIDI).

### Key Entities

- **Session candidate**: temporary, in memory, opaque `c_` id, origin (transaction, MGL compile, refinement).
- **Song candidate**: the assistant's version on a draft branch (revision, content hash, origin branch).
- **Approval**: the person's `approval` version whose content hash equals a song candidate's hash.
- **Export blob**: MGL text and MIDI bytes with hashes, returned in the result, never written.

### Non-goals

- No MCP approval tool, no file export with a destination, no MusicXML/audio changes, no new role-subset tools.
- No per-candidate approval in the plain session server (it has no studio); its blob path remains the launch grant.
- No change to the MGL language or the compiler.

## Success Criteria *(mandatory)*

- **SC-001**: An agent gets from a written plan to the person-approved song in its hands in at most 4 tool calls,
  without naming any file or folder.
- **SC-002**: Before the person approves, 100% of the agent's export attempts get nothing back and the song stays as it
  was.
- **SC-003**: 100% of agent plans that would change locked material are refused and leave nothing behind.
- **SC-004**: The documented edit operations and the operations actually accepted are the same list (0 differences).
- **SC-005**: Everything agents could already do over MCP keeps working (the existing MCP checks pass unchanged).

## Assumptions

- Storing a candidate on a draft branch is the established staging step for the person's approval (MG-331), not a
  write "without approval": the song (main branch) and the file system are never written by an agent.
- Song export is a read of a version the person approved, so it needs the read grant only.
- The person's approval is given in the studio; tests simulate it through the service API and say so.
