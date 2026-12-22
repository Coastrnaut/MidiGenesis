# Feature Specification: MCP registration refuses code-execution tools; shipped registries proven clean (MG-2961)

**Feature Branch**: `feat/r7-g131-roles`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2961. Rule-8 additions to the passed MG-183 (MCP tool registry): registration is refused
with mcp.registry.forbidden_capability (and forbidden_name) for shell, process, file, network and code-execution tools;
no shell, network, file or code tools ever. Prove the full-review residual AC-1 (workspace tools without approve or lock
tools, merge and promote only with --grant-merge, factory as sole provider builder, extension sandbox) with named tests."

## Clarifications

### Session 2026-12-21

- Q: When a tool's name and a capability both contain forbidden words, which refusal code is reported? → A: The name refusal (`mcp.registry.forbidden_name`), because names are checked before capabilities, as today.
- Q: Does the new word list also apply to every other registration route (extensions, in-app role registry)? → A: Yes: every route registers through the same registry check, so one list covers all; no route gets its own list.
- Q: Should the shipped-registry scan use the same word list as registration, or its own copy? → A: The same list (one definition), plus the approve/lock/unlock segment rule that is scan-only; the planted case proves the scan does not depend on registration having run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A code-execution tool can never be registered (Priority: P1)

A musician lets an assistant (Claude Code over the local MCP server, or the in-app roles) work on a song. The tool
registry already refuses any tool whose name or capability refers to a shell, a process, files, the network or
credentials. It now also refuses any tool whose name or capability refers to running code: eval, script(s), code,
python, lua, javascript, js, powershell, pwsh, bash, sh, interpreter, repl, wasm. The refusal leaves the registry
unchanged and names the refusal code.

**Why this priority**: the owner's rule "no shell, network, file or code tools ever"; code execution was the one family
not refused by name.

**Independent Test**: try to register one tool per code-execution word, once as a name segment and once as a
capability; every attempt is refused (name: `mcp.registry.forbidden_name`; capability:
`mcp.registry.forbidden_capability`) and the registry keeps 0 tools.

**Acceptance Scenarios**:

1. **Given** an empty registry, **When** a tool named `song.eval` (or any listed word as a whole name segment) is
   registered, **Then** it is refused with `mcp.registry.forbidden_name` and the registry has 0 tools.
2. **Given** an empty registry, **When** a tool with capability `script.run` (or any listed word as a segment) is
   registered, **Then** it is refused with `mcp.registry.forbidden_capability` and the registry has 0 tools.
3. **Given** the shipped names `mgl.compile_candidate`, `generator.run` and `harmony.key`, **When** they are checked,
   **Then** none is refused (whole segments only; "compile", "run" and "key" are not code words).
4. **Given** a title over 80 bytes or a description over 1024 bytes, **When** the tool is registered, **Then** it is
   refused with `mcp.registry.bad_text` (the existing size limits hold).

---

### User Story 2 - Every shipped registry is clean (Priority: P1)

The person can rely on every registry the product ships: the built-in server (midigenesis_mcp), the song-workspace
server (midigenesis_ws_mcp), the same server started with `--grant-merge BRANCH`, and the in-app role registry. None
holds a tool whose name or capabilities refer to shell, process, file, network, credentials or code; none holds a tool
that approves a candidate or changes a lock; song.merge and song.promote exist only when the person granted a merge
target at launch.

**Why this priority**: the full-review residual of MG-183 lists these as the guarantees to prove.

**Independent Test**: build each shipped registry in-process and count offending tools: 0 in each; song.merge and
song.promote counted in the grant registry only.

**Acceptance Scenarios**:

1. **Given** the four shipped registries, **When** each tool is inspected, **Then** 0 tools have a forbidden name or
   capability, and 0 tools have an `approve`, `lock` or `unlock` name segment.
2. **Given** the song-workspace registry without a grant, **When** it is listed, **Then** song.merge and song.promote are
   absent; **Given** the grant registry, **Then** both are present.
3. **Given** the role tool sets, **When** each role's set is read, **Then** every tool is read, analyze or propose and
   no role has more than 20 tools.

---

### User Story 3 - The checks catch planted faults (Priority: P2)

**Independent Test**: a planted registration of an `eval` tool that bypasses the word list is detected by the shipped
scan, and a planted registry carrying a `song.approve` tool is detected by the approve/lock scan.

**Acceptance Scenarios**:

1. **Given** a registry into which a tool named `score.eval` was inserted without the registration check, **When** the
   shipped-registry scan runs on it, **Then** the scan reports the tool.
2. **Given** a registry carrying `song.approve`, **When** the scan runs, **Then** it reports the tool.

### Edge Cases

- Mixed case and separators (`Run_Script`, `py-eval`): segments are compared in lower case and split on `.`, `_`, `-`,
  `/` and space, as for the existing words.
- Input property names (for example a diagnostic `code` field) are not tool names or capabilities and are not
  affected.
- An existing shipped tool whose name contains a new word: none exists (the shipped scan proves it); the tool list and
  the MCP export stay byte-identical.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Registration MUST refuse a tool whose name contains a code-execution word as a whole segment with
  `mcp.registry.forbidden_name`, leaving the registry unchanged.
- **FR-002**: Registration MUST refuse a tool with a capability containing a code-execution word as a whole segment with
  `mcp.registry.forbidden_capability`, leaving the registry unchanged.
- **FR-003**: The code-execution words are exactly: eval, script, scripts, code, python, lua, javascript, js,
  powershell, pwsh, bash, sh, interpreter, repl, wasm. "compile", "run" and "key" are not in the list.
- **FR-004**: The existing refusals (shell, process, file, network and credential words; title 1..80 bytes,
  description 1..1024 bytes) MUST keep their codes.
- **FR-005**: Each shipped registry (built-in, song workspace, song workspace with merge grant, in-app) MUST hold 0 tools
  with a forbidden or code-execution name or capability, and 0 tools with an `approve`, `lock` or `unlock` name segment.
- **FR-006**: song.merge and song.promote MUST be present only in the merge-grant registry.
- **FR-007**: Every role tool set MUST stay read, analyze or propose only, at most 20 tools per role.
- **FR-008**: The shipped tool list, the MCP export and the role tool set document MUST stay byte-identical.
- **FR-009**: The other parts of the residual are proven by their existing tests, named in the evidence list:
  MG-331 `core.mcp_song_workspace_standalone`, MG-654 `mcp.r6_promote_merge`, MG-482 provider factory tests,
  MG-096/MG-120 sandbox and extension isolation tests.

### Key Entities

- **Code-execution word**: a whole name or capability segment from the FR-003 list.
- **Shipped registry**: one of the four registries the product builds for an MCP host or the in-app roles.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 15 of 15 code-execution words refused as a name and 15 of 15 as a capability, each leaving 0 tools.
- **SC-002**: 0 offending tools across the 4 shipped registries; song.merge and song.promote in 1 of 4 registries.
- **SC-003**: 2 of 2 planted faults caught.
- **SC-004**: 0 changed bytes in the role tool set document and the MCP export; 0 roles over 20 tools.

## Assumptions

- The tests are `backlog.mg_2961.ac01_code_tools_refused`, `backlog.mg_2961.ac01_shipped_registries_clean` and
  `backlog.mg_2961.ac01_planted` (the ledger row names no test; the `backlog.mg_NNNN` form is the project's convention).
- Mock-free and offline: registries are built in-process; no provider, network or person is needed.
- The role admission check (which uses the same word list for names) needs no change: a refused name never reaches it.
