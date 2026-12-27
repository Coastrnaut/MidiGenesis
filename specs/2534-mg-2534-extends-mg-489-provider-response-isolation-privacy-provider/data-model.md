# Data model: MG-2534

Nothing new is stored. All entities are computed in memory.

## ProviderRouteRow
- `route` (string id): `claude_messages`, `claude_batch`, `claude_models`, `local_server`, `local_detect`,
  `claude_cli`, `mcp_role_tools`.
- `transport`: `guarded_http` | `cli_process` | `mcp_stdio`.
- `isolation_layer`: always true (factory ValidatingProvider, batch send or ingestion).
- `dispatch_layer`: `tool_loop` | `ingest_tool_run` | `ingest_role_result` (at least one).
- `redirect_surface`: true for `guarded_http` rows, false otherwise (stated, not assumed).
- `carries_answers`: false for `claude_models` and `local_detect`, which receive no model answer (a model list and a
  readiness probe); their isolation and dispatch layers read "none", and only their redirect refusal is asserted
  (implement-time amendment, 2026-12-22: these two routes have nothing a tool call could arrive in).
- Rule: every `LiveRoute` and `SendRoute` value maps to at least one row.

## SongFingerprint
- `head` (revision id), `branches` (sorted name -> head id), `tracks[]` (name, locked, notes sorted by stable id with
  pitch, start, duration, velocity, locked), `chords_locked[]`, `sections_locked[]`, `region_locks[]`.
- Canonical JSON bytes; equality is byte equality.

## RoleActionPolicy
- Input: role id. Output: may propose (bool). False only for a built-in profile with `proposesChanges == false`.

## CorrectionOffer
- `code` (first issue code), `lines[]` (<= 20 fixed lines), `actions` = [`ask_again`, `edit_by_hand`, `discard`],
  `base_token` (task base version), `result_hash` (hash of the issue lines).
- Transitions: offered -> ask_again (person only, head == base_token) | edit_by_hand | discard; any later choice on a
  decided offer is refused with `orch.correction.decided`.
- "Decided" is read from the task's existing lifecycle records (a later role request of the same task, or the person's
  discard of the result), not from a new stored field; the offer itself is never persisted.
