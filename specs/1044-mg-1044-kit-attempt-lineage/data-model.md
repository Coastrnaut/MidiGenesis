# Data model: MG-1044

## Attempt record (lines in `attempts.jsonl`)
Lineage: `attempt_id`, `unit`, `retry_of` ("" for first), `replicate`.
Status: closed set `ok, refused, provider_error, uncertain, invalid_export, not_sent, not_run, failed, timeout,
child_failed, cancelled, incomplete`; journal states `planned`, `started` precede the terminal line.
Refusal: `refusal_code` (always present; "" unless `refused`; workspace code verbatim), `reason` (free text).
Fidelity (pre-dispatch, in `started`): `lock_table_sha256`, `request_template_sha256`, `brief_id`, `arm`,
`model_requested`, `model_pinned`, `base_sha256`, `effort`, `brief_seed`, `arm_order_index`, `protocol_sha256`,
`release_sha`, `route`, `context_sha256`, `regen_scope_sha256`, `first_request_sha256`, `paired_attempt_id`,
`reply_kind`, S only `scope_stripped_request_sha256`.
Fidelity (end, in the terminal line): `endpoint_host[]`, `provider_calls`, `output_sha256`, `model_served[]`,
`repairs`.
Recovery: `stopped_at` (`artifact|index|terminal`) on `incomplete`.

## Index row (`index.csv`)
`path` (relative, no `..`, not absolute), `bytes`, `sha256`.

## Brief manifest (`mg.kit.brief_manifest/1`)
Per brief: `brief_id`, `lock_set_sha256`, `declared_context_sha256` (never the empty-context hash), `scope_sha256`,
`whole_song_scope_sha256`.

## Pins (`mg.kit.pins/1`)
`protocol_sha256`, `release_sha`, `model_pinned`, `effort` ("medium").

## Rules file (`mg.kit.fidelity_rules/1`)
`constants` {`empty_lock_sha256`, `empty_context_sha256`, `template_S`, `template_W`, `template_D`, `pinned_qwen`},
`arm_map` [{arm, mechanism, route, paired_arm?}], `mechanisms` {M1..M8: {required: [...], checks: [...]}}, `global`
(S9-6 checks for paid cells), `flag_rate` 0.05.

## Wire log (`mg.kit.wire/1`)
Lines `{attempt_id, seq, host, model_served, key_label, logged_at}`; operator announcements `{announce: key_label,
logged_at}`.

## Fidelity result (`mg.kit.fidelity/1`)
`checker_version`, `rules_sha256`, `attempts_total` (= ledger count), `verdicts[{attempt_id, arm, unit, first,
pass, codes[{code, field}]}]`, `per_arm[{arm, units, failing_units, rate, flagged, by_code}]`, `not_checked[]`.

## Sanitized view
Same folder layout; records with allow-listed fields; `view.json` {raw_listing_sha256, dropped_fields[]}.

## Curated collection (`mg.kit.curated/1`)
`selection: curated`, `evidence_use: not_unbiased`, `picks[{run_listing_sha256, attempt_id, artifact_sha256, reason,
chooser, rights}]`.
