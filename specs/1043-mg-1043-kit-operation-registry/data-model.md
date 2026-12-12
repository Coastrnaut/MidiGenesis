# Data model: MG-1043

## Operation descriptor
`{id, version, mechanism: "M1".."M8"|"none", route: "none"|"paid"|"loopback", input: <type name>, output: <type
name>, uses_transport: bool, max_output_bytes: int, timeout_s: int|null}`; (id, version) unique.

## Plan `mg.kit.plan/1`
`{schema, definition_id, definition_sha256, brief_set: {id, version, sha256}, master_seed, generator: "mg.kit.order/1",
mode, attempts: [...], plan_sha256}`; `plan_sha256` over the canonical plan without that field.
Attempt: `{attempt_id, brief_index, seed, arm, operation, version, unit, pair_key, arm_order_index, brief_seed}`;
`attempt_id` = `<definition id>-<brief index>-<seed>-<arm id>`; `pair_key` = `<brief index>-<seed>` for pairing
`brief_seed`, `<brief index>` for `brief`, the attempt id for `none`.

## Environment pin `mg.kit.environment/1`
Pinned: `build_id`, `tool_version`, `platform`, `operation_versions` (map id → version). Report-only: `host`,
`cpu_count`, `temp_dir`.

## attempts.jsonl line
`{attempt_id, status, code, message, mode, spy: {mock_calls, real_sends}, layers, artifact: {name, bytes, sha256}|null,
worst: {calls, max_output_bytes, worst_usd: "unpriced"}|null}`.
Status set: `planned`, `started`, `ok`, `failed`, `timeout`, `child_failed`, `not_run`, `not_sent`, `cancelled`.
The terminal set is closed by MG-1044 FR-002, which adds `refused`, `provider_error`, `uncertain`, `invalid_export`
(written by later operations, e.g. MG-1109) and `incomplete` (recovery); `planned` and `started` are journal states,
not terminal statuses.
Transitions: planned → started → (ok | failed | timeout | child_failed | cancelled); planned → not_run | not_sent;
a `started` without a terminal line becomes `failed` (`interrupted`) on resume.

## Run status
`ok` (every attempt ok), `completed_with_failures`, `not_run` (environment mismatch), `refused` (refusal before
any operation: plan_tampered, authorization_missing, operation_unknown, run_dir_not_empty).

## Result `mg.kit.result/1`
Field order: `schema, definition_sha256, plan_sha256, mode, status, environment, attempts_total, by_status,
spy, processes_started, layers, artifacts, tool_version`.

## Approved differences `mg.kit.approved_differences/1`
`{rows: [{field, old, new, reason}]}`.
