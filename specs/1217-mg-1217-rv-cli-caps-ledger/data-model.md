# Data model: MG-1217

- Usage reading (input, lane-kept): `{"schema":"mg.cli_usage_reading/1","weekly_used_percent":0..100,"read_utc":"..."}`.
- CLI usage row (`<out>/cli-usage.jsonl`, `mg.rv.cli_usage/1`): key, kind (request|loop), ok, input_tokens,
  output_tokens, cache_creation_tokens, cache_read_tokens, usage_source (cli_reported|not_reported),
  estimate_usd_api_prices, label "estimate: subscription", cost_basis "estimate_subscription", charged_usd 0,
  weekly_used_percent (number|null), usage_start (number|null), attempt, mock, utc.
- Cell record addition: `caps` {turn_cap, time_cap_seconds, output_cap_tokens}.
- Wire event `usage_stop`: reading, start, reason (delta|ceiling|unknown), utc.
