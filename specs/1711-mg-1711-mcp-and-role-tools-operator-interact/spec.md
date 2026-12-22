# Feature Specification: MG-1711 MCP and role tools, operator: interact

**Feature Branch**: `feat/r7-g133-roles` (spec folder `1711-mg-1711-mcp-and-role-tools-operator-interact`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1711 MCP and role tools, operator: interact (source CAP-0256, nearest MG-331). AC-1: hide propose tool without grant: no song.propose listed. Test backlog.cap_0256.ac01_hide_propose_tool_without_grant [fail: planted: the tools/list output where the hide step is skipped, so 'no song.propose listed' does not hold]."

**Dependency and data ownership**: Builds on MG-331/MG-332 (the song workspace tool server `midigenesis_ws_mcp`, whose
`song.propose` stores draft-branch candidates only with the person's `--grant-propose`). No open predecessor. The host's
argument handling is shared with the studio CLI group (slot 3); the change there is one line.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Should a hidden tool be removed from the host entirely, so calls get "unknown tool"? → A: No; it stays known and its call keeps the permission refusal (FR-003), so the person learns which grant is missing.
- Q: Which listing does the test read? → A: The host's tools/list reply through the same server options the host builds from its launch grants (an in-process host with the song workspace tools registered).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An assistant only sees the tools it may use (Priority: P1)

An operator starts the workspace tool server without granting proposals. The assistant connected to it asks which tools
exist; the list holds the read tools but not `song.propose`, so the assistant does not plan around a tool it may not
use. Started with `--grant-propose`, the list holds `song.propose` as before. A call to `song.propose` without the grant
is still refused, naming the missing permission, exactly as before.

**Why this priority**: AC-1; listing a tool that will always be refused invites wasted turns.

**Independent Test**: backlog.cap_0256.ac01_hide_propose_tool_without_grant passes; its planted variant (the hide step
skipped) fails its oracle.

**Acceptance Scenarios**:

1. **Given** a song workspace host without the propose grant, **When** the client lists tools, **Then** `song.propose`
   is not listed and `song.info`, `song.read` and `song.history` are.
2. **Given** a host with the propose grant, **When** the client lists tools, **Then** `song.propose` is listed.
3. **Given** a host without the grant, **When** the client calls `song.propose` anyway, **Then** the call is refused
   with the permission message naming `candidate.write` and nothing is stored.
4. **Given** the planted host that skips the hide step, **When** the same oracle runs, **Then** it reports
   `song.propose` listed and fails.

### Edge Cases

- The merge tools (`song.merge`, `song.promote`) are already registered only with `--grant-merge`; unchanged.
- `midigenesis_mcp` (the general server) lists exactly the same tools as before; its catalogue and goldens are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Without the propose grant, the song workspace host's tool list MUST NOT contain `song.propose`, nor
  `song.compose_draft`, the other tool that needs the same candidate.write grant.
- **FR-002**: With the propose grant, the list MUST contain `song.propose` and `song.compose_draft` (unchanged).
- **FR-003**: A call to an unlisted tool that the host still knows MUST be refused exactly as before (permission
  refusal naming the missing capability, nothing run).
- **FR-004**: No other server's tool list, catalogue or golden changes; offline only.

## Success Criteria *(mandatory)*

- **SC-001**: 0 of 1 ungranted listings show `song.propose`; 1 of 1 granted listings show it.
- **SC-002**: The planted no-hide listing is caught (1 of 1).

## Assumptions

- Hiding is a listing decision of the host; the tool stays registered so that its refusal keeps naming the permission.
