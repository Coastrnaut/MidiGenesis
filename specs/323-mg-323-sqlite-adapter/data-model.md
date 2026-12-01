# Data Model: MG-323 SQLite adapter

Tables are the MG-319 schema (src/workspace/schema/0001_initial.sql). Mapping from MG-322 records:

| Record | Table(s) | Notes |
|---|---|---|
| WorkspaceRecord | workspace (singleton = 1) | uuid, schema_version, title, created_at, app_version |
| BranchRecord | branches | head_revision, forked_from nullable; kind main/draft/alternative; archived 0/1 |
| RevisionRecord | revisions + revision_parents (ordinal 0..7) | plan_hash NULL iff plan_state none |
| CheckpointRecord | checkpoints | draft_hash -> blobs (kind draft) |
| EventRecord | events (seq autoincrement) | subject nullable |
| blobs | blobs | size = length(data), kind list, created_at |
| migrations | schema_migrations | version, name, sha256, applied_at |

Store options: `readOnly` (default false), `busyTimeoutMs` (default 5000, 0..600000), `appVersion` (recorded only by
the service). Diagnostics: sqliteVersion, journalMode, synchronous, foreignKeys, applicationId, userVersion.

Timestamps are MG-318 UTC text (24 characters).
