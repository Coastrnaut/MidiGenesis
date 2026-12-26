# Contract: what the approval check asks

| Command | mode | provider | model | share |
|---|---|---|---|---|
| `production` | paid | claude | `--claude-model`, default `claude-opus-5-5` | `--share` |
| `connect` without `--claude no` | paid | claude | `--pin-model`, default `newest-opus` | `--share` |
| `connect --claude no` | local_model | local | as before | none |
| `resolve`, `--choice retry` (default) | as `resume` | as `resume` | as `resume` | as `resume` |
| `resolve --choice abandon` | none needed | | | |
| `provider_smoke` | paid | claude | `claude-opus-5-5` | `--share` |
| `provider_smoke --skip-claude` | local_model | local | the local model | none |
| other commands | as before | `--provider` | `--model` or the provider's default | as before |

Order in every command: usage errors (exit 2), then consent.denied (exit 3), then auth.* (exit 3), then the share, the run lock and the key.

`production --resolve ID --choice abandon`: no approval and no consent is asked; a given record is still checked. Exit 0 when the decision is
recorded, 3 when the work folder has no campaign or the request cannot be given up.

`provider_smoke`: record command `provider-smoke`, cap at least 0.50 USD (`auth.cap_too_low`), exit 3 before the key file is read.

`--mock yes --backend cli` with a program that lacks the stand-in mark: `real.cli_program`, exit 2, nothing started.

Unknown option for the command: `real.unknown_option`, exit 2, nothing written.
