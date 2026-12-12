# Feature Specification: Tool bridge MCP server (MG-1210)

**Feature Branch**: `feat/mg-1210-1214-cli-bridge` (spec folder `specs/1210-mg-1210-bridge-mcp-server`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "MG-1210 bridge-mcp-server. A small per-loop stdio MCP server (the tool bridge) that a Claude
Code CLI cell starts through its MCP configuration; it exposes exactly the cell's tool set and forwards each tool call to
the parent run over a local pipe, with no file, shell or network access of its own. Ledger MG-1210; gap analysis
docs/lab/engineering/claude-api-parity/cli-backend-gap-analysis.md feature B1."

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md "Work autonomously"): recommended defaults, recorded as reversible lead decisions.

- Q: How does the bridge identify a forwarded call to the parent, given MCP tool calls carry no tool_use id? → A: The
  bridge numbers calls `mcp-1`, `mcp-2`, ... in arrival order and sends that id with the call; the parent uses it as the
  call's correlation id (FR-003).
- Q: What does the bridge answer for an unlisted tool: a JSON-RPC error or a tool result with the error flag? → A: A
  JSON-RPC error "invalid params" (-32602) with the message "unknown tool", plus the refusal notice to the parent; the
  parent decides whether the loop stops (MG-1211) (FR-004).
- Q: How long does the bridge wait for the parent's answer to one call? → A: At most 120 seconds, then the CLI gets an
  error answer and the bridge exits (FR-006); the CLI's own per-cell time cap still applies on top.

## User Scenarios & Testing *(mandatory)*

The users are the experiment lanes that run a cell on the CLI backend (owner request 2026-12-11 ~17:00 EST: run
experiments through the Claude API or, when credits run out, through Claude Code CLI) and the research session that must
trust that a CLI cell was offered the same tools as an API cell.

### User Story 1 - The CLI sees exactly the cell's tools (Priority: P1)

When a CLI cell starts, the CLI connects to the bridge and asks for its tools. The bridge answers with exactly the tools
the parent run offers for this loop: the same names, descriptions and input schemas, byte for byte, and nothing else.

**Why this priority**: a CLI cell that sees a different tool set is not the same experiment cell; every comparison and
the census (MG-1213) rest on this.

**Independent Test**: a scripted MCP client connects to the bridge, which is linked to a test parent; the listed tools
are compared with the parent's definitions.

**Acceptance Scenarios**:

1. **Given** a parent offering three tools, **When** the client asks for the tool list, **Then** it receives exactly those
   three tools, in the parent's order, with names, descriptions and input schemas whose serialized bytes equal the
   parent's.
2. **Given** the client sends the initialize handshake, **When** the bridge answers, **Then** it names itself `mgcell`,
   declares only the tools capability and agrees a protocol version.

---

### User Story 2 - A tool call round-trips through the pipe (Priority: P1)

The CLI calls a listed tool. The bridge forwards the call (tool name and input) to the parent over the local pipe and
returns the parent's answer (text and error flag) to the CLI unchanged.

**Why this priority**: the tools only work if their calls reach the parent's handlers, which hold the snapshot, locks and
limits (MG-1211).

**Independent Test**: the same call is made in process and through the bridge; the returned text and error flag are
compared.

**Acceptance Scenarios**:

1. **Given** a listed tool, **When** the client calls it, **Then** the answer's text and error flag equal the in-process
   handler's result for the same input.
2. **Given** the parent answers a call as an error, **When** the bridge relays it, **Then** the client receives the same
   text with the error flag set.

---

### User Story 3 - Nothing else is reachable (Priority: P1)

A call to a tool that was not listed is refused by the bridge without forwarding its input; every method other than
initialize, ping, tools/list and tools/call is answered "method not found"; the bridge reads no file, starts no process
and opens no network connection.

**Why this priority**: the experiment model must never get shell, file, network or code tools (CLAUDE.md; owner ruling
Q2/Q8 below).

**Independent Test**: the scripted client calls an unlisted tool and asks for resources and prompts; the parent's log
shows the unlisted name only as a refusal notice.

**Acceptance Scenarios**:

1. **Given** an unlisted tool name, **When** the client calls it, **Then** the client gets a refusal, the parent receives
   a refusal notice naming the tool (no input), and no handler runs.
2. **Given** a request for resources, prompts or any other method, **When** the bridge answers, **Then** the answer is
   "method not found".
3. **Given** the pipe to the parent is closed or answers malformed data, **When** the client calls a tool, **Then** the
   client gets an error answer and the bridge exits without retrying.

### Edge Cases

- A line longer than the bound (1 MiB) on either side: refused as an error, the bridge exits.
- A notification (a message without an id): no answer is sent.
- Malformed JSON from the CLI: a parse-error answer; the bridge keeps serving.
- tools/list before initialize: answered (the CLI controls the order); the list never changes during a loop.
- Arguments that are not an object: refused with "invalid params" without forwarding.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The bridge MUST serve the MCP stdio protocol (one JSON-RPC message per line) for initialize, ping,
  tools/list and tools/call, and MUST answer every other request with "method not found".
- **FR-002**: The bridge MUST obtain its tool list from the parent over the local pipe once at start and MUST list
  exactly those tools in the parent's order, with name, description and input schema serialized byte for byte as the
  parent sent them.
- **FR-003**: A call to a listed tool MUST be forwarded to the parent with its name and input object, and the parent's
  answer (text, error flag) MUST be returned unchanged as one text content item.
- **FR-004**: A call to an unlisted tool, or with input that is not an object, MUST be refused without forwarding its
  input; for an unlisted name the parent MUST receive a refusal notice naming the tool.
- **FR-005**: The bridge MUST have no file, shell, process or network access of its own: it talks only to its standard
  input and output and to the one local pipe it was given on its command line.
- **FR-006**: A closed, silent (no answer within 120 seconds) or malformed pipe MUST give the CLI an error answer and end the bridge; nothing is retried
  or resent.
- **FR-007**: Messages longer than 1 MiB on either side MUST be refused and end the bridge.
- **FR-008**: The bridge MUST be startable both by a test program and by `mg_real_run tool-bridge --pipe NAME`; the
  `mg_real_run` subcommand wiring belongs to MG-1215 (group C), which calls the same entry point.

### Key Entities

- **Cell tool set**: the ordered tool definitions (name, description, input schema) the parent offers one loop.
- **Pipe message**: one JSON object per line between bridge and parent: list request and answer, call request and
  answer, refusal notice.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the parent's tools are listed with byte-identical definitions, and 0 extra tools.
- **SC-002**: For every scripted call, the bridged answer equals the in-process answer (0 differences in text or error
  flag).
- **SC-003**: 100% of calls to unlisted tools are refused with 0 handler runs; 100% of other methods get "method not
  found".
- **SC-004**: A broken pipe ends the bridge with an error answer in under 5 seconds, with 0 resends.

## Assumptions

- Owner ruling on the CLI defaults (relayed by the PM about 17:40 EST on 2026-12-11, verbatim "yea approved as
  recommended"): the CLI is used only by experiment lanes started explicitly with `--backend cli` and never by the in-app
  path (Q2); Claude Code's stored credentials are never touched (Q6, the bridge reads no file at all); research v2's
  isolation flags are used and recorded on every cell (Q8, recorded by the runner MG-1212 and group C); CLI cells are a
  separate arm, never pooled (Q5). Q3, Q4 and Q7 (usage stops, announced switches, transcripts) belong to group C and D.
- The bridge is a child of the CLI; the CLI is a child of the parent run. The pipe name is unique per loop and known only
  to the parent and the MCP configuration it writes.
- No real `claude` executable is run by this feature's tests; a scripted MCP client stands in for the CLI.
- MCP protocol versions accepted: 2025-06-18, 2025-03-26 and 2024-11-05; any other requested version is answered with
  2025-06-18 (the client may then disconnect).
