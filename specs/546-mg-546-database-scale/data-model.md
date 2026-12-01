# Data model: MG-546 Database scale

Migration 0007 (additive): indexes for the growing-table lookups that the plan check finds scanning or sorting (final
list recorded in the migration and in evidence/plans.log). No table, column or row changes.

Report `mg.workspace.scale.v1`: `metadata` (cpu, os, compiler, qt, sqlite, build_config, timestamp_utc, load_before,
load_after), `sizes[]` {versions, build_ms, counts {revisions, sessions, tasks, candidates, proposals, decisions,
events, checkpoints, blobs}, db_bytes, wal_samples [{after_versions, wal_bytes}], wal_after_truncate_bytes, lookups[]
{name, samples, p50_ms, p95_ms, max_ms}, peak_working_set_bytes, pruning {before, after, identical, versions_verified}},
`plans[]` {name, sql, lines[], indexed}, `memory_ratio`, `memory_ratio_ok` (<= 1.25).
