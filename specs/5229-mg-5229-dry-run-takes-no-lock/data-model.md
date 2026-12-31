# Data model: A dry run takes no run lock and reads no key ring

No stored record changes. The plan of a real dry run with a share:

| Field | Where | Value |
|---|---|---|
| `recorded_amounts` | `caps` of `dry-run.json`; top level of `preflight.json` | `not_read` |
| `note` | beside it | the sentence of the contract |
| `share`, `combined_cap_usd` or `profile_combined_cap_usd`, `hard_stop`, `hard_stop_reached` | also in `preflight.json` | the fixed limits |
| `allowance_note` | `preflight.json` | `at most; less when less is left in the share`, for `allowance_usd` and `stop_line_usd` |
| `committed_usd`, `room_usd`, `combined_used_usd`, `combined_room_usd`, `profile_used_usd`, `credit_gate.used_usd`, `credit_gate.room_usd`, `remaining_usd` | as before in practice dry runs | left out |
| `limits.share_spent_usd` | both | `not read` |

Practice dry runs and dry runs without a share have no field `recorded_amounts`.
