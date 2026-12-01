# Research: MG-359 Session lifecycle

## Store in existing tables, without a new migration

**Decision**: Store session and task state in the existing MG-319 records.

**Rationale**: The schema already declares `sessions` (branch, mode, brief, policy, status), `tasks` (role, scope, base revision, sets, provider profile, seed, budget, status), `task_dependencies` and `events`. These tables are the authority named in autocreator.md section 5. Adding a numbered migration now would leave a gap (0005..0009 are reserved), and the current migration verification assumes contiguous versions.

**Alternatives considered**: A new migration `0010_orchestration.sql` with `task_states` and `task_transitions` tables. Rejected for now because it duplicates existing tables and creates the version gap. It can be revisited if queries on history become hot.

## Exact state comes from append-only transition events

**Decision**: Each task transition is an append-only event. Replaying those events gives the exact task state, and the coarse `tasks.status` column is written in the same transaction as a consistency check.

**Rationale**: The 0001 status vocabulary cannot distinguish ready from queued. An append-only event log is also the history that MG-357 validates, so a lost or forged step is detected on load, not hidden.

## Compare-and-set on the expected from-state and transition count

**Decision**: Each update states the from-state and transition count the caller expects, and the write checks both.

**Rationale**: This is the same stale-update refusal as the revision token (autocreator.md section 5, "no stale overwrite"). It works on both stores without row versions.

## The restart rule runs as an explicit step

**Decision**: Recovery after a restart is an explicit, recorded, idempotent step, separate from load.

**Rationale**: Load stays a read with no side effects. The caller (GUI or CLI on reopen) runs recovery once. Recovery records system transitions and never dispatches, which matches "do not send automatically" in section 6.

## Relation to the MG-330 composer session record

**Decision**: Keep the MG-330 composer session record and the MG-359 durable sessions side by side for now.

**Rationale**: The MG-330 record (`mg.composer.session/1`, merged during this work) holds the legacy studio panel's composer session in the checkpoint draft bundle. MG-359 stores the durable orchestration session (task DAG, lifecycle, history) in the workspace tables. The type names were kept apart (`ws::SessionRow` here, `ws::SessionRecord` there). Moving the studio panel onto MG-359 sessions belongs to the orchestration GUI features that come later.

## Sources

No external sources are cited. This feature is an internal persistence design based on autocreator.md sections 5 and 6 and on the SQLite transaction behavior already documented for MG-323/324.
