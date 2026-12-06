# Contract: studio provider, consent and budget commands (MG-685)

Envelope `mg.studio.cli/1`; exit codes from the one R6-061 table. Errors listed with their exit code.

## provider list
Result `{providers:[{class, available, default, is_mock, live, remote, cost_usd|null, consent_scope|null, select}]}`
for offline (default), mock, replay, local, cloud. Needs no song.

## provider show <class>
Result: the one entry of `provider list` plus `rules` (one-line strings). Unknown class: `studio.usage.provider_class` (2).

## provider select --provider SPEC
Result `{outcome:"selected", stored:false, provider_class, provider, is_mock, live, cost_usd, file_sha256, consent_scope,
consent_recorded, calls_available}`. Errors: `studio.usage.provider` (2), `studio.provider.unavailable_in_cli` (7),
`studio.io.provider_file`, `studio.io.audit_encrypted` (3), `studio.parse.provider_file` (4).

## provider send [--provider SPEC] --prompt TEXT [--session L] [--model M] [--max-tokens N] [--out FILE] [--overwrite]
Persistent project only. Result on success: the manifest fields (data-model.md) plus `reply`. Errors:
`studio.usage.*`/`studio.usage.params` (2), `studio.io.*` (3), `studio.parse.provider_file` (4),
`studio.output.exists`, `studio.provider.unavailable_in_cli`, `studio.host.no_persistent_store` (7),
`studio.consent.required` (8), `studio.budget.no_session`, `studio.budget.exhausted` (9),
`studio.provider.<failure>` (10): timeout, refusal, malformed_reply, uncertain_delivery, rate_limited, server_error,
overloaded, malformed_response, replay_diverged, replay_exhausted, replay_no_transcript, replay_truncated_audit, ...
The provider is called at most once; never another provider, never a resend. `--dry-run`: outcome `would_send`.

## consent show
Result `{consents:[{scope, recorded, flag|null, actor|null, recorded_at|null}]}` for scopes mock and replay.

## consent record --scope S --i-agree
Persistent project only. Result `{outcome:"recorded", scope, flag:"--i-agree", actor:"cli", recorded_at}`. Without
`--i-agree`: `studio.usage.params` (2), nothing recorded. Unknown scope: `studio.usage.scope` (2); `local`/`cloud`:
`studio.provider.unavailable_in_cli` (7).

## budget show [--session L]
Result `{sessions:[{label, limits{max_requests, max_input_tokens, max_output_tokens, max_cost_usd}, usage{requests,
input_tokens, output_tokens, known_cost_usd, unknown_cost_attempts}, attempts{<state>: n}, open_attempts}]}`.
Unknown label: `studio.budget.no_session` (9).

## budget check [--session L] [--provider SPEC] --prompt TEXT [--max-tokens N] [--model M]
Result `{outcome:"admitted"|"refused"|"no_session", session, reservation{input_tokens, output_tokens, cost_usd},
dimension|null}`; exit 0; nothing written.

## budget set --session L [--max-requests N] [--max-input-tokens N] [--max-output-tokens N] [--max-cost-usd X]
Persistent project only. Result `{outcome:"opened", session, limits}`. Existing label: `ws.service.exists` (7).
Invalid limits: `studio.usage.limits` (2).
