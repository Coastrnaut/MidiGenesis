# Data model: MG-366 Manual edit synchronization

- **SyncTask**: task id, read set (MG-364), ingest scope (MG-362), final flag.
- **SyncReport**: head revision and token, previous token, tasks labelled stale (ids), candidates rebased (old -> new record), staged for review (records with reasons), unchanged (records), stored (false on read-only).
- Records: MG-364 `task.stale` / `candidate.stale`, MG-365 `candidate.conflict` / `candidate.rebased`; no new record kinds.
