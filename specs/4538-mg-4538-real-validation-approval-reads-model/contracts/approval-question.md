# Contract: what the approval check asks

| Command | mode | provider | model | share |
|---|---|---|---|---|
| `production` | paid | claude | `--claude-model`, default `claude-opus-5-5` | `--share` |
| `connect` without `--claude no` | paid | claude | `--pin-model`, default `newest-opus` | `--share` |
| `connect --claude no` | local_model | local | as before | none |
| other commands | as before | `--provider` | `--model` or the provider's default | as before |

Order in every command: usage errors (exit 2), then consent.denied (exit 3), then auth.* (exit 3), then the share, the run lock and the key.

`production --resolve ID --choice abandon`: no approval and no consent is asked; a given record is still checked. Exit 0 when the decision is
recorded, 3 when the work folder has no campaign or the request cannot be given up.

Unknown option for the command: `real.unknown_option`, exit 2, nothing written.
