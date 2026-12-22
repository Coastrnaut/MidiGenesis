# Data Model: MG-2775

- **Wire-log line** (wire.jsonl, one JSON object per line): existing fields unchanged; new optional fields
  `request_key` (string, the checkpoint key; present only when a checkpoint is in use) and `attempt` (integer 1..99, the
  run's `--attempt`; present only with a checkpoint). Line kinds stamped: `dispatch`, `result`, `replayed` (new), `loop_replayed`,
  `uncertain_not_resent`, `replay_refused`.
- **Request key**: `<window or role key>#<ordinal>` for single-turn requests, `loop:<window>#<ordinal>` for CLI tool
  loops (MG-1218).
- Rule: within one process each request key appears on at most one `dispatch` line; across processes of one run a
  key's attempt is equal.
