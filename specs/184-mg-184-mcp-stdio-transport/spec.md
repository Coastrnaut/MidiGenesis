# Feature Specification: MG-184 MCP stdio transport

**Feature Branch**: `worktree-agent-a5acff6114b76b712` (spec directory `184-mg-184-mcp-stdio-transport`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-184 MCP stdio transport: Implement native C++ executable with initialize, lifecycle, tools/list and tools/call per supported protocol. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Interoperability fixture and no stdout logging corruption. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What is the executable called and how is it configured? → A: `midigenesis_mcp` (built in every preset, links the core and
  the tool-service library only). Flags: `--verbose` (debug logs), `--quiet` (errors only; default warnings+info at startup/
  shutdown), `--root DIR` (repeatable, MG-185), `--version` and `--help` (outside protocol mode). Unknown flags: usage on stderr,
  exit 2, nothing on stdout.
- Q: How are errors in tool calls reported? → A: Unknown tool, missing/non-string name, non-object arguments → JSON-RPC `-32602`.
  Argument schema violations, handler failures and exceeded budgets → result with `isError: true`, one text content block listing
  the issues and no `structuredContent` (so structured content always conforms to the output schema). Successful calls return one
  text block (compact JSON or the tool's text) plus `structuredContent`.
- Q: What exactly is checked by the interoperability fixtures? → A: Three input files under `tests/fixtures/mcp/interop/`
  (legacy 2025-11-25 session, modern 2026-07-28 session, hostile/noise session plus a generated 1.1 MiB line); a CMake-script test
  runs the built executable with stdin from the file and separate stdout/stderr capture and checks exit 0, the exact number of
  responses, that every stdout line is one JSON object with `jsonrpc` "2.0" and exactly one of result/error and no `method`, at
  least 3 stderr lines in verbose mode, and byte equality with a reviewed golden output (`@VERSION@` substituted). The golden
  files are reviewed by hand against `docs/mcp/protocol.md`; the structural checks are independent of them.
- Q: What is the per-call time budget? → A: 10 s wall time (cooperative: checked when the handler returns and by long-running
  handlers through the deadline); exceeding it yields an error result. Input size is the primary bound (1 MiB per message).
- Q: Which results carry `resultType` and server identity? → A: Modern (2026-07-28) results carry `"resultType":"complete"` and
  `_meta["io.modelcontextprotocol/serverInfo"]` (name `midigenesis`, title, version); legacy results follow the 2025-11-25 shapes
  without `resultType`, with `serverInfo` only in the initialize result. `capabilities` = `{"tools":{"listChanged":false}}`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A local tool server a Claude client can launch (Priority: P1)

A user registers MidiGenesis with Claude Desktop or Claude Code as a local server. The client launches one native executable,
talks to it over standard input/output, discovers its tools and calls them, using either the current protocol revision
(per-request version metadata) or the previous one (initialization handshake), exactly as pinned in MG-182.

**Why this priority**: Without the executable no MCP tool is usable; it is the integration point for every later tool feature.

**Independent Test**: Feed recorded client sessions (legacy handshake session and modern stateless session, shaped after the
official examples) to the executable and compare its output line by line with the expected responses.

**Acceptance Scenarios**:

1. **Given** a legacy client, **When** it sends initialize (2025-11-25), the initialized notification, ping, tools/list and
   tools/call, **Then** each request receives exactly one response with the same id, in order, with the negotiated revision.
2. **Given** a modern client, **When** it sends server/discover, tools/list and tools/call with 2026-07-28 metadata, **Then**
   each response is complete, identifies the server and needs no prior handshake.
3. **Given** a modern request with an unsupported revision, **Then** the response is the "unsupported protocol version" error
   listing the supported revisions.
4. **Given** standard input reaches end of file, **Then** the server exits promptly with success.

---

### User Story 2 - Nothing but protocol messages on standard output (Priority: P1)

The client parses every line of standard output as a protocol message; a single log line, banner or blank line there breaks the
session. All diagnostics must go to standard error, where Claude Desktop records them in its server log.

**Why this priority**: The acceptance names "no stdout logging corruption" explicitly.

**Independent Test**: Run sessions with maximum verbosity and hostile input (garbage lines, batches, invalid ids, an oversized
message, control characters in arguments); every standard-output line is a single valid response object and standard error
contains the logs.

**Acceptance Scenarios**:

1. **Given** verbose logging, **Then** standard error has log lines and standard output has only responses.
2. **Given** malformed or oversized input lines, **Then** the server answers with parse or invalid-request errors and keeps
   serving the following lines.
3. **Given** notifications (valid or invalid), **Then** nothing is written to standard output for them.

---

### User Story 3 - Safe failure for tool problems (Priority: P2)

Unknown tools, malformed call parameters and arguments that violate a tool's schema must produce the documented protocol or tool
errors without crashing or leaking internals.

**Independent Test**: Calls to an unknown tool, with non-object arguments and with schema-violating arguments yield -32602 or an
error result respectively.

### Edge Cases

- Last message without a trailing newline; Windows CRLF line endings; empty lines between messages.
- A second initialize on the same process; server/discover without modern metadata after a legacy handshake.
- Command-line misuse (unknown flag) reports to standard error and exits with a usage code, writing nothing to standard output.
- Standard output closed by the client: the server exits instead of spinning.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST provide a native executable that serves MCP over standard input/output only (no listener, socket,
  HTTP or child process).
- **FR-002**: It MUST implement the legacy lifecycle (initialize with version negotiation, initialized notification, ping) and the
  modern stateless model (per-request metadata, server/discover) exactly as recorded in MG-182.
- **FR-003**: It MUST implement tools/list (all registered tools, deterministic order, single page) and tools/call (argument
  validation, content plus structured content, isError) over the MG-183 registry.
- **FR-004**: Every standard-output line MUST be one complete JSON-RPC response with no embedded newline; requests are answered
  in order; notifications are never answered; the server never sends requests.
- **FR-005**: All logging MUST go to standard error, with a selectable verbosity; logs MUST never appear on standard output.
- **FR-006**: Input lines larger than 1 MiB, unparseable lines, batches and invalid envelopes MUST be answered with the MG-182
  error codes and MUST NOT stop the server.
- **FR-007**: The server MUST exit with success at end of input and when standard output is closed.
- **FR-008**: An interoperability fixture set (legacy session, modern session, hostile session) MUST be run against the built
  executable as automated tests, including the core-only build.
- **FR-009**: Tool calls MUST be bounded by a per-call time budget and reported as tool errors when exceeded.

### Key Entities

- **Server**: registry, options (log level, time budget, workspace), legacy session state (negotiated revision).
- **Interop fixture**: input lines, expected output lines, expected response count, minimum stderr lines.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 recorded sessions (legacy, modern, hostile) produce exactly the expected responses; 100% of standard-output lines
  are valid single-line responses.
- **SC-002**: With verbose logging, 0 log bytes on standard output and at least 3 log lines on standard error per session.
- **SC-003**: The server exits with success within 60 s of end of input in every fixture (typically well under 1 s).
- **SC-004**: All existing tests stay green in Debug, Release and core-only builds; compatibility matrix rows gain process-level
  evidence.

## Non-goals

- No HTTP/SSE/WebSocket transport, no resources, prompts, subscriptions, logging notifications, tasks or elicitation.
- No pagination beyond a single page (the tool list is small); a non-empty cursor is refused.
- No real Claude Desktop / Claude Code run in this repository.

## Assumptions

- MG-182 protocol pin and MG-183 registry exist; MG-185 adds workspace sessions configured by `--root`.
