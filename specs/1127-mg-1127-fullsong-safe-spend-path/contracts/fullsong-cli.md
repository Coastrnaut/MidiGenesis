# Contract: `real_validation fullsong` (FS-A changes)

Options added or tightened (all others unchanged; unknown names already exit 2 with `real.unknown_option`):

| Option | Values | Refusal |
|---|---|---|
| `--song-cap-usd` | USD decimal > 0, <= 6 fraction digits | bad value 2; missing on a Claude key-ring non-dry run 2; with `--provider local` or `--variant offline` 2; above the share room 3 `budget.song_cap_over_room` |
| `--mock-script` | ok, local_fail, gen_f16, gen_f16_fail_window, window_ok, window_repair, window_tools, window_loop, window_uncertain | unknown 2; any script without `--mock yes` 2 |
| `--repairs` | 0..4 | 2 |
| `--critique` | 0..3 | 2 |
| `--workers` | 1..16 | 2 |
| `--max-tokens` | 1..128000 | 2 |
| `--timeout` | 1..3600 | 2 |
| `--check-draft`, `--no-think`, `--mock`, `--dry-run` | yes, no | 2 |
| `--rich-tools` | yes, no (yes needs `--variant tool_use`) | 2 |
| `--windows` | all, first-window-per-track, keys:K[,K...] (known keys) | 2 |
| `--variant` | plan_only, tool_use, offline | 2 with a usage line |
| `--key-file` | removed from fullsong | 2 `real.unknown_option` |

Claude mock run that is not a dry run without `--key-ring-ledger`: exit 2.

Wire refusals (exit 3 at the end of the run, run halted, nothing sent for the refused request):

| Code | When |
|---|---|
| `real.song_cap` | this run's charged + in-flight + worst > song cap |
| `budget.credit_gate` | key-ring route: ring spent + reserved (this request included) > 800 USD |

`result.json` new fields: `mock`, `song_cap_usd`, `charged_usd`, `credit_gate_usd`, `stop_reason`.

`dry-run.json` (schema `mg.real.dry_run/1`, unchanged name): cells carry the real `first_input_tokens`; header adds
`iteration_bound`, `song_cap_usd`; `caps.credit_gate` on ring runs; reason `budget.credit_gate` when used + W > 800.
