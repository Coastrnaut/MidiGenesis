# Feature Specification: MG-1951 MCP and role tools, system: create

**Feature Branch**: `feat/r7-g133-roles` (spec folder `1951-mg-1951-mcp-and-role-tools-system-create`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1951 (CAP-0403 part 1, nearest MG-191, MG-198). AC-1: The MCP server's server/discover and tools/list results carry ttlMs and cacheScope, and the golden lines are updated. Test mcp.discovery_cache_hints [fail: tools/list has no cache hints]."

**Dependency and data ownership**: Builds on MG-191/MG-198 (protocol revision 2026-07-28 support; caching hints on the
resources and prompts results). No open predecessor. Part 2 (the multiverse tool) is MG-1952.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Should the song workspace host's tool list get ttlMs 0 (no caching) because it depends on grants? → A: No; the list
  is fixed for the life of the host process, so ttlMs stays 3600000 and only cacheScope becomes "private".
- Q: How is the planted variant made? → A: The test also reads a golden-style reply with the hints removed and must
  report it missing (the oracle is a function of the reply, run on the real reply and on the stripped one).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A client knows how long the catalogue stays valid (Priority: P1)

An MCP client on protocol revision 2026-07-28 asks the server what it offers (server/discover) and which tools it has
(tools/list). Each answer says how long it may be cached (ttlMs) and for whom (cacheScope), as the resources and prompts
answers already do, so the client does not re-ask on every turn.

**Why this priority**: AC-1.

**Independent Test**: mcp.discovery_cache_hints; the interop goldens hold the new fields.

**Acceptance Scenarios**:

1. **Given** a 2026-07-28 session, **When** the client sends server/discover, **Then** the result has ttlMs 3600000 and
   cacheScope "public".
2. **Given** a 2026-07-28 session on the general server, **When** the client sends tools/list, **Then** the result has
   ttlMs 3600000 and cacheScope "public".
3. **Given** a legacy 2025-11-25 session, **When** the client sends tools/list, **Then** the result has no ttlMs and no
   cacheScope (unchanged).
4. **Given** the song workspace host (its list depends on the person's launch grants), **When** tools/list is answered on
   2026-07-28, **Then** cacheScope is "private".

### Edge Cases

- The tool entries themselves are unchanged; only the result object gains the two fields.
- tools/list with a bad cursor is still an error (no hints on errors).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On revision 2026-07-28, server/discover and tools/list results MUST carry `ttlMs` and `cacheScope`.
- **FR-002**: The values MUST follow the existing static rule: ttlMs 3600000; cacheScope "public", or "private" when the
  server's tool list depends on a bound song workspace and its grants.
- **FR-003**: Legacy 2025-11-25 results MUST stay byte-identical.
- **FR-004**: The interop goldens MUST be regenerated with their tool and the change named (modern and resources goldens
  only where they hold these results); the tool catalogue golden is unchanged.

## Success Criteria *(mandatory)*

- **SC-001**: 2 of 2 modern results (discover, tools/list) carry both fields; 0 legacy results do.
- **SC-002**: A server without the hints (planted) is caught by the test.

## Assumptions

- "public" means the answer is the same for every client of this server binary; "private" means it depends on this
  host's launch.
