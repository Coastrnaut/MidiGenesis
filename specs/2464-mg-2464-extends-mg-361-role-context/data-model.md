# Data Model: MG-2464

## ProposalLineage (on StagedProposal and RoleToolSession::Staged)
- `callIndex` (int, 0-based position in the run's executed calls)
- `tool` (MCP name)
- `tracks`: list of `{track: stable id, name, change: changed|added|removed}`, sorted by track id
- `noop` (bool): true when the candidate changes nothing
- `recorded` (bool): false when read from a record written before MG-2464 (old route: empty list)

## MissingOperation
- `role`, `tool` (clipped to 64 characters; characters outside `[A-Za-z0-9_-]` escaped as `\xNN`)
- `reason`: `not_in_role_set` | `inadmissible` | `unknown`
- `calls` (int >= 1)
- At most 32 per role, in first-refusal order.

## RoleToolRun additions
- `boundWorkspace` (workspace id string, set when the tools are built)
- `missing` (list of MissingOperation, filled by `missingOperations(...)` after the loop)

Validation: a propose call with a base revision not in the bound song's store → `mcp.roletools.song_mismatch`, nothing staged, handler of the registry never called.
