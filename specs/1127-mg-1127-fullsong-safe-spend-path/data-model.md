# Data Model: FS-A fullsong safe spend path

## FullsongOptions (parsed once, strict)

| Field | Option | Default | Rule |
|---|---|---|---|
| variant | `--variant` | plan_only | plan_only / tool_use / offline |
| repairs | `--repairs` | 2 | 0..4 |
| critique | `--critique` | 1 | 0..3 |
| workers | `--workers` | 1 | 1..16 (forced to 1 on the Claude and GEN routes, as today) |
| maxTokens | `--max-tokens` | 8192 local / 3000 claude | 1..128000 |
| timeout | `--timeout` | 900 local / 300 claude | 1..3600 |
| checkDraft, richTools, noThink | `--check-draft`, `--rich-tools`, `--no-think` | no | yes/no; rich-tools yes needs tool_use |
| windows | `--windows` | all | all / first-window-per-track / keys:K1,K2,... (known keys, at least one) |
| mock, dryRun | `--mock`, `--dry-run` | no | yes/no |
| songCapMicros | `--song-cap-usd` | none | USD > 0, at most 6 fraction digits; required on a Claude ring non-dry run |

## WireState additions

| Field | Meaning |
|---|---|
| songCapMicros (optional) | per-run song cap |
| chargedMicrosThisRun | sum of charged amounts this process (micro-USD, rounded up) |
| creditGate (bool) | apply the 800 USD ring credit gate (fullsong ring runs) |
| haltReason | existing; new values `song_cap`, `credit_gate` |

## Dry-run cell (`dry-run.json` cells[])

`cell` (window key), `requests`, `first_input_tokens` (real estimate + 400), `worst_usd`. Header adds `iteration_bound`,
`song_cap_usd`, and caps row `credit_gate` {`gate_usd`, `used_usd`, `room_usd`} on ring runs.

## result.json additions

`mock`, `song_cap_usd` (number or null), `charged_usd`, `credit_gate_usd` (ring runs, else null), `stop_reason`
(`none` | `song_cap` | `credit_gate` | the wire halt reason).

## Mock scripts (state machine per request)

| Script | Window request in P | Window request in T |
|---|---|---|
| window_ok | valid patch | valid patch (no tool call) |
| window_repair | attempt 0: non-JSON; repair: valid | same |
| window_tools | valid patch | no tool result yet: call first offered tool with `{}`; after a tool result: valid patch |
| window_loop | valid patch | always a tool call |
| window_uncertain | the run's 2nd adapter request: timeout failure after dispatch; else valid | same |
