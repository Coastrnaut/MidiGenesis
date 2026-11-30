# Feature Specification: MG-201 MCP end-to-end

**Feature Branch**: `worktree-agent-aaa4b5b3f3248b5cd` (spec directory `201-mg-201-mcp-end-to-end`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-201 MCP end-to-end: Compose, analyze, revise and export original song through MCP with Claude
client if authorized. Acceptance: Mock protocol and real client evidence separated; offline server works without cloud."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What is the "mock protocol" evidence? → A: CTest `mcp.end_to_end` (`tests/scripts/mcp_end_to_end.py`), a scripted protocol
  client (not a model) driving the real executable; its transcript from the gate run is stored in
  `.autonomy/evidence/MG-201/automated-session/transcript.json`. The real-client evidence stays in
  `.autonomy/evidence/MG-201/real-client-session/claude-code-session.json` (owner, Claude Code 2.1.312, 2026-11-30, read-only
  tools), unmodified.
- Q: Does this run start a real Claude session? → A: No; no model, credential or network is used by this feature. The recipe in
  `docs/mcp/end-to-end.md` tells the owner how to repeat a full compose-revise-export session with Claude Code (grants
  candidate.write and export.render, underscored allow-list); a Desktop run stays documented only.
- Q: How is "offline" demonstrated? → A: The server has no network code (threat check surface scan of `src/mcp`, CTest
  `governance.threat_model`) and the end-to-end test needs only the local process and a temporary directory; the MG-200 core check
  also runs in the Qt-free preset.
- Q: How is the real-client file protected? → A: The MG-201 core-check step compares its SHA-256 with the value recorded in the
  end-to-end document; any change fails the check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A complete composing session through the server (Priority: P1)

A host connects to the installed server, keeps the connection open and, one request at a time, opens a session, finds and opens an
original song, inspects it, proposes a harmonic idea, regenerates a part into a candidate, compares the candidate with the
original, revises the candidate, and exports the revision as MIDI and MusicXML, in both protocol eras, without any network and
without writing any file.

**Why this priority**: The feature's scope is the whole compose-analyze-revise-export loop.

**Independent Test**: Run the real server process with a temporary workspace holding an original song, drive the session as a
scripted host with the input kept open, check each reply's content (tracks, metric count, candidate ids and revisions, MIDI header
and checksum, MusicXML root), then close the input and check the exit code, stdout purity and that the workspace is unchanged.

**Acceptance Scenarios**:

1. **Given** a running server with candidate and export grants, **When** the scripted host performs the legacy-era session,
   **Then** every step returns a valid result and the exported MIDI checksum matches its bytes.
2. **Given** the same process, **When** the host switches to per-request metadata (modern era), **Then** discovery and a second
   session with a MusicXML export succeed.
3. **Given** the input is closed, **When** the server notices end of input, **Then** it exits with code 0 within 10 s, and no file
   in the workspace was created or changed.

### User Story 2 - Real client evidence kept separate (Priority: P1)

A reviewer can tell at a glance which evidence comes from a scripted protocol client (automated, every build) and which comes from a
real Claude client session (owner-run, recorded once), and can repeat the real session with a documented recipe.

**Independent Test**: The end-to-end documentation names both evidence sources with their locations and kinds; the real-client
evidence file exists, is unchanged by this feature and records the client, date and tools called; the recipe gives the exact host
commands with underscored tool names.

### Edge Cases

- A host that sends `initialize` and later modern requests on the same process (dual-era) is served in both eras.
- A failing step stops the check with the step and server stderr shown; the server process is always terminated.
- Real Claude Desktop sessions were not observed; the recipe says so and no Desktop claim is made.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An automated test MUST drive the built server process interactively (input kept open, replies awaited one by one)
  through: discovery/initialize, tool listing, a resource read, session and project opening, inspection, metrics, a harmonic idea,
  regeneration into a candidate, comparison, a revision on the candidate, inspection of the revision, MIDI export with checksum
  check, quota and permission status, session close, and a modern-era session with discovery and MusicXML export.
- **FR-002**: The test MUST check stdout purity, exit code 0 at end of input within 10 s, and an unchanged workspace.
- **FR-003**: The test MUST run without network access or cloud services (only the local process and a temporary directory).
- **FR-004**: Documentation MUST separate scripted-protocol evidence (test name, transcript) from real-client evidence (file path,
  client version, date, tools called) and MUST give a manual recipe for Claude Code (observed) and Claude Desktop (documented only).
- **FR-005**: The real-client evidence file MUST NOT be modified; the automated transcript is stored separately.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the scripted steps (at least 15 tool calls across both eras) succeed in the automated test.
- **SC-002**: The server exits 0 within 10 s of end of input and the workspace digest is identical before and after.
- **SC-003**: The two kinds of evidence are stored in different locations and labelled; the real-client file is byte-identical to
  its committed version.

## Assumptions

- Python 3.10+ is available to CTest (as for `mcp.stdio_interactive`); the test is skipped by CMake when it is not.
- The song used is an original two-track study written for the test.
- Authorization for real-client runs is the owner's (recorded in the existing evidence file); this feature runs no model.
