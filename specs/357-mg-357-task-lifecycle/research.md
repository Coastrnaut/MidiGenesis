# Research: MG-357 Task lifecycle

## Explicit transition table

- **Decision**: One explicit static transition table, with actor permissions for each move. No ad-hoc checks at call sites.
- **Rationale**: Tests, documentation (through the JSON export) and the later progress map all read the same source.
- **Alternatives considered**: Implicit status strings, as in the current `tasks.status` column, which has no transition rules. Rejected, because nothing would stop an illegal or automated approval.

## Restart of a running task

- **Decision**: A running task becomes uncertain when a dispatch may have been sent.
- **Rationale**: autocreator.md section 5, commit protocol step 1, says a crash around dispatch is conservatively uncertain. Without provider support, nothing proves a remote request was never sent.
- **Alternatives considered**: Always interrupted. Rejected, because it would hide possible charges.

## Workspace task status column

- **Decision**: Keep the MG-319 `tasks.status` column as a projection of the lifecycle state.
- **Rationale**: Migration 0001 is pinned and released. Its CHECK vocabulary differs: it has no `ready`, `waiting_approval` or `succeeded`. Changing it would need a table rebuild with foreign keys disabled, and the schema validator forbids that in DDL. MG-359 stores the authoritative state in a new migration and keeps the column consistent in the same transaction.
- **Alternatives considered**: Rebuild `tasks`. Rejected.

## User rejection

- **Decision**: A rejection is failed, with reason "rejected".
- **Rationale**: The plan fixes the nine states, and failed is already user-retryable.

## Sources

No external sources. This is an internal contract derived from autocreator.md sections 5 and 6, so no source IDs are used.
