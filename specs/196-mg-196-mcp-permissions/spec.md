# Feature Specification: MG-196 MCP permissions

**Feature Branch**: `worktree-agent-a6be11ea8ebfa5468` (spec directory `196-mg-196-mcp-permissions`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-196 MCP permissions: Classify read, candidate write, project mutation and export; user grants per
capability. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Unauthorized mutation
denied, no shell/network/credential tool. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: Which capabilities are granted by default and which can the user grant? -> A: Closed set gains `audit.read` (read-only
  class). Default grants: `mgl.read`, `score.read`, `catalog.read`, `workspace.session`, `audit.read`. User launch grants:
  `--grant candidate.write`, `--grant export.render` (repeatable). `project.mutate` is grantable only by the embedding
  application's API (no built-in tool uses it); `--grant project.mutate` or any other name is a usage error (exit 2).
- Q: Where is the decision enforced and how is a denial reported? -> A: In the server before argument validation and before the
  handler: unknown tool stays JSON-RPC `-32602`; a known tool lacking grants returns a tool result with `isError: true` and text
  `mcp.permission.denied: <tool> needs <caps> (class <class>); the user grants ... when starting the server`; nothing runs. Tool
  handlers keep their own MG-195 export check (defense in depth, fed from the same policy).
- Q: How do per-session restrictions work? -> A: `WorkspaceSessions::restrictSession(sessionId, caps)` (embedding API) stores an
  allowed subset for that session; for a call whose `session_id` argument names a restricted session, the effective grants are
  server grants intersected with the subset. Narrowing only; removed with the session. `workspace.session` and `audit.read` are always kept
  in a restriction (closing the session and reading the status must stay possible).
- Q: What is audited and where is it visible? -> A: A ring buffer of 256 entries: `seq`, `tool` (registered name or `(unknown)`
  clipped to 64 bytes), `side_effect`, `capabilities`, `decision` (allowed|denied|unknown_tool), `outcome` (ok|error|not_run),
  `duration_ms`; no arguments, results, session ids or text. Each denial is also logged to stderr at info level. Tool
  `permissions.status` (read_only, `audit.read`; optional `session_id`, `audit_limit` 0..100 default 20) returns `granted`,
  `not_granted`, `launch_grantable`, `session_restriction` (when restricted), `audit` (newest last) and `audit_total`.
- Q: Which names are refused as shell/network/credential tools? -> A: Existing segments (shell, exec, process, spawn, cmd, file,
  path, fs, dir, net, http, url, socket, download) plus credential, credentials, secret, secrets, password, passwd, token, tokens,
  apikey, keychain, keyring, vault, network, web, fetch, upload, curl, wget, browser. Verified against every built-in tool name,
  capability and input property name (no collisions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing changes unless the user granted it (Priority: P1)

A user connects an assistant to the MidiGenesis tool server. Out of the box the assistant can read: validate MGL, inspect opened
projects, browse catalogs and preview music. Every tool is classified as read, candidate write, project mutation or export by the
capabilities it declares, and a call runs only when every capability it needs is granted. Writing temporary candidates and
exporting content each need a grant the user gives when starting the server; changing the user's project is never grantable from
the assistant's side. A denied call runs nothing, changes nothing and says which capability is missing and how the user can grant
it.

**Why this priority**: "Unauthorized mutation denied" is the acceptance.

**Independent Test**: Start a server with default grants; call a candidate-writing tool, an export tool and a (test) project
mutation tool; each is denied with the missing capability named and the session unchanged; grant candidate writing and repeat:
only that class now succeeds.

**Acceptance Scenarios**:

1. **Given** default grants, **When** a candidate-writing tool is called, **Then** it is denied and no candidate exists.
2. **Given** default grants, **When** a read tool is called, **Then** it runs.
3. **Given** a project-mutation tool, **When** called without a project-mutation grant, **Then** it is denied; that grant cannot be
   given on the server command line.
4. **Given** the user granted candidate writing, **Then** candidate-writing tools run and export tools are still denied.

---

### User Story 2 - No shell, network or credential capability can exist (Priority: P1)

The tool catalog contains only typed musical tools. The capability set is closed; any tool or capability whose name refers to
shell, process, files, paths, network, web, credentials, secrets, passwords or tokens is refused at registration, and no grant can
name one.

**Independent Test**: Try to register tools named after shell, network and credential access and capabilities with those words;
all are refused; try to grant such capabilities; refused; scan the built-in catalog: none present.

**Acceptance Scenarios**:

1. **Given** a tool named with a credential or network word, **Then** registration is refused.
2. **Given** a grant naming an unknown or forbidden capability, **Then** it is refused and the server does not start.

---

### User Story 3 - Per-session narrowing, status and audit (Priority: P2)

The embedding studio can narrow the grants of one workspace session (for example a read-only session) without affecting others.
The assistant can ask which capabilities are granted (server and session) and read a bounded audit of recent tool calls: tool,
class, capabilities, decision, outcome and duration, never arguments, results or secrets.

**Independent Test**: Narrow a session to read-only; candidate writing in that session is denied while another session can write;
the status tool reports both; the audit lists denied and allowed calls in order, bounded to its capacity, with no argument values.

**Acceptance Scenarios**:

1. **Given** a session narrowed to read-only, **When** a candidate write targets it, **Then** denied; another session is unaffected.
2. **Given** many calls, **Then** the audit holds at most its capacity, oldest dropped first, with a running total.
3. **Given** a call with distinctive argument text, **Then** that text never appears in the audit or status output.

### Edge Cases

- Unknown tool names stay protocol errors (not audited as allowed).
- A grant repeated twice is idempotent; revoking a default grant is possible only for the embedding studio.
- Narrowing can never widen beyond the server grants.
- Session closed after narrowing: its restriction disappears with it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every tool MUST belong to exactly one class (read, candidate write, project mutation, export) consistent with its
  declared capabilities from the closed set.
- **FR-002**: A call MUST run only when all its capabilities are granted for the server and, if it names a session that has a
  restriction, for that session; otherwise it is denied with a typed reason naming the missing capabilities, and nothing runs.
- **FR-003**: Default grants MUST be read only (MGL reading, score reading, catalogs, workspace sessions, audit reading).
  Candidate writing and export are granted only by the user at server start; project mutation never from the command line.
- **FR-004**: The registry MUST refuse tools and capabilities referring to shell, process, file, path, network, web, credential,
  secret, password or token access; grants MUST be limited to the closed capability set.
- **FR-005**: The server MUST keep a bounded audit of tool calls (tool, class, capabilities, decision, outcome, duration) without
  arguments, results or secrets, and expose grants and audit through a read-only status tool.
- **FR-006**: The embedding application MUST be able to narrow one session's grants; narrowing never widens.

### Key Entities

- **Capability**: one of the closed set; default-granted or user-granted.
- **Permission policy**: granted capabilities of the server.
- **Session restriction**: optional subset for one workspace session.
- **Audit entry**: sequence, tool, class, capabilities, decision, outcome, duration.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of calls to candidate-writing, export and project-mutation tools without the matching grant are denied and leave
  the session unchanged.
- **SC-002**: 0 tools or capabilities in the catalog refer to shell, network, file, path or credential access; 100% of attempts to
  register or grant one are refused.
- **SC-003**: 100% of tool calls appear in the audit (up to its capacity) and 0 audit entries contain argument values.
- **SC-004**: Existing tests stay green in Debug, Release and core-only builds; tool listings remain byte-identical for existing
  tools.

## Non-goals

- No interactive per-call approval dialog over MCP (the server never sends requests to the client), no persistent grant storage,
  no authentication of clients (stdio, single local user), no project mutation tools.

## Assumptions

- MG-183 registry classes and MG-195 export class/capability exist; the MG-195 export confirmation becomes the `export.render`
  grant of this policy. Hosts (Claude Code, Claude Desktop) keep their own per-tool approval prompts; this policy is enforced inside
  the server regardless of the host.
