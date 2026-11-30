# Feature Specification: MG-198 MCP host configuration

**Feature Branch**: `worktree-agent-aaa4b5b3f3248b5cd` (spec directory `198-mg-198-mcp-host-configuration`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-198 MCP host configuration: Document actual Claude Desktop and Claude Code configuration, path
quoting and local launch. Acceptance: Test with supported client when available; no claim without observed handshake."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers. Host facts verified on the official
pages (research.md, accessed 2026-11-30).

- Q: How is the generator invoked? → A: `midigenesis_mcp --print-config HOST [--name NAME] [--exe PATH] [--root DIR]...
  [--grant CAP]...` with HOST one of `claude-code`, `mcp-json`, `claude-desktop`, `all`; `--exe` defaults to the running
  executable's absolute path. Output to stdout, warnings to stderr, exit 0; refusals exit 2 with nothing on stdout.
- Q: Which quoting rules apply to the command line? → A: Windows command-line rules (as parsed by CommandLineToArgvW / the C
  runtime): an argument with a space, tab, `&`, `|`, `<`, `>`, `^`, `(`, `)`, `;`, `,` or `%` is wrapped in double quotes;
  trailing backslashes inside quotes are doubled; arguments containing `"` are refused. Works when pasted into PowerShell and
  cmd.exe for the plain paths used here.
- Q: Which tools go into the allow-list example? → A: every registered tool runnable under the default grants (all its capabilities in defaultGrants(): this includes workspace.open_session, whose class is candidate_write but whose only capability workspace.session is a default grant), in host form
  `mcp__<name>__<tool with dots replaced by _>`, sorted; the rule text also says `mcp__<name>` allows all tools of the server.
- Q: How is "build tree" detected? → A: purely by path: a path component named `build` or `out`, or a component starting with
  `build-`/`cmake-build`, case-insensitive; no file-system probe (reversible heuristic, warning only).
- Q: What counts as an observed handshake? → A: only the owner's recorded Claude Code 2.1.312 session
  (`.autonomy/evidence/MG-201/real-client-session/claude-code-session.json`); Claude Desktop stays "documented only".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Register the server with Claude Code (Priority: P1)

A Windows user who installed the MidiGenesis MCP server wants Claude Code to start it with their chosen music folders and grants.
They ask the server to print the exact registration command (and the equivalent shared project file entry), paste it into a
terminal, and see the server connected. Paths with spaces are quoted so the command works as pasted.

**Why this priority**: Claude Code is the host the owner actually used (real session recorded 2026-11-30).

**Independent Test**: Ask the server for the Claude Code configuration with two roots (one containing spaces) and one grant;
the printed command contains the server name, the separator between host options and server arguments, every root and grant in
order, each path quoted exactly once; the printed project file entry parses as JSON and round-trips the same command and
arguments.

**Acceptance Scenarios**:

1. **Given** an installed executable path and roots, **When** the user asks for the Claude Code configuration, **Then** the output
   is a single command line plus a JSON project-file entry that name the same executable and arguments.
2. **Given** a root containing a space, **When** the configuration is printed, **Then** the command line quotes that argument and the
   JSON escapes backslashes.
3. **Given** the user wants to pre-approve read-only tools, **When** the configuration is printed, **Then** it lists the host-side tool
   names in the form the host actually exposes (dots replaced by underscores, prefixed with the server name), never the dotted names.

### User Story 2 - Register the server with Claude Desktop (Priority: P1)

The user asks for the Claude Desktop configuration and gets a complete JSON document to merge into the Desktop configuration file
at its documented Windows location, plus the instructions to restart Desktop and where the server's log appears.

**Independent Test**: Print the Desktop configuration; it parses as JSON with an `mcpServers` object holding the server entry with
absolute command and arguments; the accompanying notes name the documented file location and log file.

**Acceptance Scenarios**:

1. **Given** roots and grants, **When** the Desktop configuration is printed, **Then** it is valid JSON with absolute paths only.
2. **Given** a relative root or executable path, **When** the configuration is requested, **Then** the request is refused with a
   clear message (hosts start the server from an unspecified working directory).

### User Story 3 - Install a stable copy outside the build tree (Priority: P2)

A developer must not register the executable inside the build directory: Windows locks a running executable, so a rebuild fails
while the host keeps the server open. The documentation gives the install steps (copy to a per-user folder) and the generator
warns when the executable it is asked to register lies in a build tree.

**Independent Test**: Request a configuration for an executable whose path contains a build directory; the output carries a
warning line on the diagnostic stream and still prints the configuration; an installed path produces no warning.

### Edge Cases

- Paths containing double quotes or control characters: refused (not valid Windows paths; cannot be quoted safely).
- A grant outside the launch-grantable set: refused with the same message as the server's `--grant`.
- No roots: allowed (the server then lists no projects); the output notes that no workspace is configured.
- Unknown host name: usage error, exit code 2, nothing on standard output.
- Environment-variable syntax (`%LOCALAPPDATA%`) in Desktop JSON is not expanded by Desktop: the generator always prints expanded
  absolute paths; the Claude Code project file supports `${VAR}` expansion but the generator still prints absolute paths.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server executable MUST offer a configuration mode that prints, to standard output, the configuration for one of:
  Claude Code command line, Claude Code project file entry, Claude Desktop configuration, or all three, then exits without serving.
- **FR-002**: The configuration MUST contain the absolute executable path, each workspace root and each grant in the order given,
  an optional server name (default `midigenesis`; letters, digits, `_` and `-`) and, for Claude Code, a scope (local by default,
  project or user).
- **FR-003**: Command-line output MUST quote arguments that contain spaces or shell-special characters and MUST NOT quote twice;
  JSON output MUST be valid JSON with escaped backslashes.
- **FR-004**: Relative paths, network (UNC) paths, paths with quotes or control characters, unknown grants and unknown hosts MUST be refused with a
  typed message on the diagnostic stream and exit code 2.
- **FR-005**: The output MUST include the host-side tool name rule (server name prefix, dots replaced by underscores) and an
  allow-list example of the tools that run under the default (read-only) grants in that form, derived from the registry (not hand-written).
- **FR-006**: When the executable path lies in a build tree the generator MUST warn on the diagnostic stream (install a copy).
- **FR-007**: Documentation MUST give the verified host facts (file locations, command syntax, scopes, restart, logs, output limits,
  tool naming) with official source URLs and access date, the install procedure, and MUST distinguish observed client handshakes
  (Claude Code 2.1.312, 2026-11-30, evidence file) from documented-only rows (Claude Desktop).
- **FR-008**: Nothing in this feature edits any host configuration file; the generator only prints.

### Key Entities

- **HostConfigRequest**: host kind, server name, executable path, roots, grants.
- **HostConfig output**: command line text, JSON documents, notes (file location, restart, logs, tool-name rule, allow-list).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 100% of the documented cases (spaces, no roots, several grants, Desktop/Code/project file), the printed JSON
  parses and its command and arguments equal the request.
- **SC-002**: 100% of the refusal cases exit with code 2 and print nothing on standard output.
- **SC-003**: The allow-list contains exactly the registry tools whose capabilities are all default grants, each in host form, each at most 128 characters.
- **SC-004**: Every host fact in the documentation cites an official URL with access date 2026-11-30; observed vs documented rows
  are labelled.

## Assumptions

- Windows is the only supported platform; the generator prints Windows paths as given (after absolutization check).
- Default install location documented: `%LOCALAPPDATA%\MidiGenesis\mcp\midigenesis_mcp.exe` (the location the owner used);
  reversible default.
- The real Claude Code handshake was observed by the owner on 2026-11-30; Claude Desktop is documented only (no observed handshake
  in this run), so no Desktop claim beyond the official documentation is made.
- No network access by the product; the official pages were read on the development machine only.
