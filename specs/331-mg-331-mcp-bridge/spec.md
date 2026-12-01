# Feature Specification: MG-331 MCP bridge

**Feature Branch**: `worktree-agent-adf6eb756eeebc91e` (spec directory `331-mg-331-mcp-bridge`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-331 MCP bridge: Route approved local MCP workspace operations through same revision-aware API. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Untrusted client cannot write directly to DB or bypass grant/lock checks. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: ADR R3-0001 (MCP: workspace-enabled MCP reads snapshots and submits candidates; approval remains
user-only; front ends never touch the database). MG-322 shared command contract `mg.workspace.command/1` with
host-bound actor (`Host::Mcp` acts as an agent; payload "actor" fields ignored); MG-196 MCP permissions (closed
capability set, launch grants, audit); MG-185 opaque handles and no path arguments; MG-329 candidate storage.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Which MCP operations are exposed for the song workspace? → A: Read (info, current version with optional full
  score, history) with the default read grant, and one write: propose a complete changed score as a candidate, with
  the launch-granted candidate-write capability. No approve, restore, merge, lock, branch-delete or main-branch write.
- Q: Who is the caller of an MCP workspace operation? → A: Always the assistant agent bound by the hosting process
  (role "assistant"); any identity in arguments is rejected by the closed input schema, never interpreted.
- Q: Where do MCP candidates go? → A: A new draft branch per proposal (`assistant/c-<base sequence>[-n]`) forked at
  the revision named by the caller's token, one agent revision; main is never changed by MCP.
- Q: How is "cannot write directly to the database" demonstrated? → A: Three ways: the existing architecture check
  scans src/mcp for database APIs and the database file name; the tool input schemas accept no path, file or SQL
  field; and the automated MCP test drives the real server with forbidden arguments and actions, checking that nothing
  is written.
- Q: Is a workspace-enabled MCP executable delivered here? → A: No. The tools are a library registration that a host
  binds to a workspace service (the studio, or a later workspace-enabled stdio target, MG-332 sequencing); the existing
  `midigenesis_mcp` executable and its built-in catalog stay unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An assistant can read the song and propose, nothing more (Priority: P1)

A musician connects a local assistant through the MCP tool server to an open song workspace. With the default grants
the assistant can read the current version, its history and branches. If the musician granted candidate writing at
launch, the assistant can submit a change as a candidate on its own draft branch, prepared against a revision token.
The assistant can never change the main branch, approve, change locks, touch the database or name a file path.

**Independent Test**: run the workspace tools through the MCP server with and without the candidate grant and try every
forbidden action.

**Acceptance Scenarios**:

1. **Given** default grants, **When** the assistant reads the song, **Then** it receives the head version's token and
   summary; **When** it proposes, **Then** the call is denied for the missing grant and audited.
2. **Given** the candidate grant, **When** it proposes against the current token, **Then** a candidate revision exists
   on a new draft branch authored by the assistant and main is unchanged.
3. **Given** the candidate grant, **When** it proposes against a stale token, touches locked material, targets main,
   claims to be the user, or passes a path or SQL text, **Then** the request is refused with a typed reason and nothing
   is written.

### User Story 2 - The person approves assistant candidates in the studio (Priority: P1)

A candidate proposed over MCP is listed for the person, who approves it through the same document path as any other
approval (base token and lock checks, hash equal to the stored candidate).

**Acceptance Scenarios**:

1. **Given** an MCP candidate prepared against the current version, **When** the person approves, **Then** the new head
   equals the candidate (hash) and is authored by the person.
2. **Given** the song changed after the candidate, **When** approved, **Then** refused as stale.

### User Story 3 - Existing MCP behaviour unchanged (Priority: P2)

The existing tool server, its registry, catalog documentation and MG-185 file-based workspace sessions work exactly as
before; the song-workspace tools exist only where a host binds a workspace.

### Edge Cases

- Workspace opened read-only (another instance holds the lock): reads work; proposals refused read-only.
- Oversized or malformed score payloads: refused by input validation before any storage access.
- Unknown or extra arguments (for example "actor", "caller", "path", "sql"): refused by the input schema.
- Quota or deadline exceeded: refused by the existing server quotas.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Song-workspace tools MUST reach the workspace only through the shared command contract / workspace
  service; no MCP code may open, query or name the database (architecture check).
- **FR-002**: The caller identity MUST be bound by the host (MCP = assistant agent); identity fields in arguments MUST
  be rejected.
- **FR-003**: Read tools MUST require only default read grants; the propose tool MUST require the launch-granted
  candidate-write capability; there MUST be no tool that approves, changes locks, restores, merges or writes main.
- **FR-004**: Proposals MUST be stored as candidate revisions on new draft branches prepared against a caller-supplied
  revision token, with the workspace's stale, lock and permission checks.
- **FR-005**: Every call MUST be recorded in the existing MCP audit without arguments or results.
- **FR-006**: Inputs MUST be bounded and validated (opaque ids, token format, score size).
- **FR-007**: The person MUST be able to approve an MCP candidate through the document approval path with hash and
  base-token checks.
- **FR-008**: Existing MCP tool registry, catalog documentation and tests MUST be unchanged.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of forbidden actions in the automated matrix are refused with nothing written.
- **SC-002**: 100% of accepted candidates in the test produce a head whose hash equals the candidate hash.
- **SC-003**: Existing MCP tests pass unchanged; the architecture check reports no database access outside the
  storage adapter.

## Assumptions

- Granting candidate writing is a launch-time person decision (MG-196); no new consent UI here.
- The workspace-enabled host is the studio process or a test harness binding a WorkspaceService; a separate
  workspace-enabled MCP executable is a follow-up (CLI bridge MG-332 sequencing).

## Non-goals

- Remote transports, provider calls, MCP approval tools, history rewriting.
