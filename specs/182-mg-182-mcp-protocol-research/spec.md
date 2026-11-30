# Feature Specification: MG-182 MCP protocol research

**Feature Branch**: `worktree-agent-a5acff6114b76b712` (spec directory `182-mg-182-mcp-protocol-research`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-182 MCP protocol research: Pin supported MCP revision and Claude Desktop/Code integration; select stdio JSON-RPC only initially. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Official protocol source and compatibility matrix with tested versions. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers (no rights, credentials, spend or
publication involved; research used public official pages only, from the development machine, never from the product).

- Q: Which MCP revisions does the server support? → A: Dual-era, exactly two: modern `2026-07-28` (per-request `_meta`
  version, mandatory `server/discover`) and legacy `2025-11-25` (`initialize` handshake), newest first. Older legacy revisions
  (2025-06-18, 2025-03-26, 2024-11-05) are not served: a legacy `initialize` naming them receives `2025-11-25` per the legacy
  negotiation rule and the client decides whether to disconnect. Reversible: extending the list is one constant plus fixtures.
- Q: How is a request without modern metadata treated? → A: Before a successful legacy `initialize`, any request other than
  `initialize`/`ping` lacking `_meta["io.modelcontextprotocol/protocolVersion"]` (or the required `clientCapabilities`) is
  refused with `-32602` (Invalid params, the code the 2026-07-28 base protocol mandates for missing required metadata) and
  `data.supported` listing the revisions. After a legacy `initialize` on the same stdio process, such requests are served under
  the negotiated legacy revision. A request that carries modern metadata is always served statelessly by its own version.
- Q: Which error codes may the server emit? → A: JSON-RPC 2.0 codes `-32700`, `-32600`, `-32601`, `-32602`, `-32603` and the
  MCP-defined `-32022` (UnsupportedProtocolVersion). Never `-32000..-32019` (legacy range, SHOULD NOT be used), never `-32002`
  or `-32042` (MUST NOT be emitted under 2026-07-28), never other codes in `-32020..-32099`.
- Q: How are odd revision strings handled? → A: Any string that is not exactly a supported revision is unsupported; the echoed
  `requested` value is the original string clipped to 64 bytes (non-string values echo as JSON `null`).
- Q: What makes a compatibility row "tested"? → A: A CTest in this repository that feeds the exact client message shape (from
  the official examples) to the product's version-selection logic (MG-182) or the stdio server executable (MG-184 onward) and
  checks the outcome. Rows about the real Claude Desktop / Claude Code applications stay "documented, not tested here" until a
  human runs them; the matrix lives in `docs/mcp/protocol.md` and a test checks its revision list equals the product constant.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A pinned, sourced protocol decision (Priority: P1)

The maintainers who build the MidiGenesis tool server (MG-183..MG-201) need one authoritative record of which Model Context
Protocol (MCP) revisions the server speaks, which transport it uses and why, taken from the official specification (URL, access
date, exact facts) rather than from memory or third-party summaries.

**Why this priority**: Every later MCP feature (registry, transport, sessions, tools) depends on this decision; a wrong or
unsourced pin would make the server incompatible with Claude Desktop/Claude Code or silently diverge from the protocol.

**Independent Test**: Read the research record; every protocol fact used by later features cites an official page with an access
date, and the pinned revision set is stated once, matching the single machine-readable list used by the product.

**Acceptance Scenarios**:

1. **Given** the research record, **When** a reviewer looks up the supported revisions, **Then** exactly one ordered list is
   given (newest first) with the official source page and access date for each revision.
2. **Given** the product's protocol constants, **When** they are compared with the research record, **Then** they are identical
   (checked by an automated test).
3. **Given** any transport other than stdio (HTTP, SSE, WebSocket, sockets), **Then** the record states it is out of scope and
   the product contains no listener or network transport for MCP.

---

### User Story 2 - Compatibility matrix with honestly tested rows (Priority: P1)

A user wiring MidiGenesis into Claude Desktop or Claude Code wants to know which client/protocol combinations work, and which
were actually tested versus only expected from documentation.

**Why this priority**: The acceptance of this feature is "official protocol source and compatibility matrix with tested versions";
untested claims would violate the project's evidence rules.

**Independent Test**: Every matrix row marked "tested" names the automated test (fixture) that exercises it and that test passes;
rows involving the real Claude Desktop or Claude Code applications are marked "documented, not tested here".

**Acceptance Scenarios**:

1. **Given** a modern-era client message (per-request protocol version metadata) at a supported revision, **Then** version
   selection accepts it (tested).
2. **Given** a modern-era client at an unsupported revision, **Then** the outcome is the protocol's "unsupported protocol version"
   error listing the supported revisions and echoing the requested one (tested).
3. **Given** a legacy-era client opening with an initialization handshake at a supported legacy revision, **Then** the same
   revision is selected; at an unknown or older revision, the newest supported legacy revision is offered instead (tested).
4. **Given** a modern-era request missing the required protocol metadata, **Then** it is refused as invalid parameters (tested).

---

### User Story 3 - Integration recipe for Claude Desktop and Claude Code (Priority: P2)

A user wants exact, offline configuration steps to register the local tool server with Claude Desktop and Claude Code on
Windows, using only documented configuration mechanisms and without granting shell, file-system or network tools.

**Why this priority**: Needed for real use, but the server executable itself arrives in MG-184; the recipe can be written now
and is verified against official documentation, not against the real applications.

**Independent Test**: The recipe cites the official configuration pages (file locations, configuration keys, command syntax) with
access dates and states that it has not been run against the real applications in this repository.

### Edge Cases

- A client requests a revision string that is syntactically odd (empty, very long, non-date): treated as unsupported, never
  crashes, echoed back bounded in length.
- A client sends both modern metadata and a legacy handshake: modern per-request metadata wins for that request.
- Revision lists drift: a newer official revision appears after this research; the record states the access date and the update
  procedure (re-verify, extend the single list, add fixtures) rather than silently assuming compatibility.
- Message batching (JSON arrays) is not part of the pinned revisions and is refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST record, for each pinned MCP revision, the official specification URL, access date and the exact
  facts relied on (message framing, version negotiation, lifecycle, tools listing/calling, error codes).
- **FR-002**: The supported revisions MUST be defined in exactly one product location, ordered newest first, and an automated test
  MUST verify it matches the research record.
- **FR-003**: Version selection MUST follow the pinned revisions' rules: modern requests carry the version per request and an
  unsupported version yields the "unsupported protocol version" error with the supported list and the requested value; legacy
  initialization echoes a supported requested version or offers the newest supported legacy revision.
- **FR-004**: The only transport in scope MUST be stdio with newline-delimited JSON-RPC 2.0 messages; no MCP listener, socket or
  HTTP transport may exist.
- **FR-005**: The project MUST publish a compatibility matrix (client era/revision x server behaviour, plus Claude Desktop and
  Claude Code integration rows) where every "tested" row names an automated test in this repository and every other row is
  labelled as documented-only.
- **FR-006**: The project MUST document how to register the local server with Claude Desktop and Claude Code on Windows from the
  official configuration documentation, including log locations, without claiming the real applications were exercised.
- **FR-007**: Protocol error codes used by the server MUST come from JSON-RPC 2.0 or the MCP-defined set; codes MCP forbids new
  implementations to emit MUST NOT be used.
- **FR-008**: A request lacking the required modern metadata before any legacy initialization MUST be refused as invalid
  parameters listing the supported revisions; the echoed requested revision MUST be at most 64 bytes.

### Key Entities

- **Protocol revision**: identifier (date string), era (modern or legacy), official source URL, access date.
- **Compatibility row**: client, client era/revision, expected outcome, evidence (test name or "documented only").
- **Version decision**: requested revision, selected revision or refusal with supported list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of protocol facts used by MG-183..MG-185 cite an official page with access date.
- **SC-002**: The supported revision list appears once in the product and an automated check proves it equals the research record.
- **SC-003**: At least 6 compatibility matrix rows are tested by automated fixtures, all passing; 0 rows claim testing against the
  real Claude Desktop or Claude Code applications.
- **SC-004**: All existing tests remain green in Debug, Release and core-only builds.

## Non-goals

- No HTTP, Streamable HTTP, SSE or WebSocket transport, no OAuth, no listening sockets.
- No running of the real Claude Desktop or Claude Code applications; no network access from tests.
- No resources, prompts, sampling, elicitation, subscriptions, tasks or other MCP extensions in this feature.
- No implementation of the server loop itself (MG-184) or tools (MG-183, MG-185+).

## Assumptions

- The official specification site was reachable during development research (2026-11-30); the product itself never contacts it.
- Revision 2026-07-28 is the current ("latest") revision and 2025-11-25 is the newest legacy revision on that date.
- Claude Code documentation states its v2 client runtime speaks 2026-07-28 to servers that support it and otherwise connects as
  the v1 runtime (legacy revisions); Claude Desktop registers local stdio servers through `claude_desktop_config.json`.
