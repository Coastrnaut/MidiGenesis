# Data model: classification (match rows, only with a background)

- `label`: `common_pattern` | `near_copy` | `no_hit`
- `common_share`: number in [0, 1]; 0 when the row shares no sequence
- `sources`: [{`label`, `sequences`}] at most 8, by `sequences` descending, then label
- `sources_dropped`: int
- `rule`: "common = held by at least 2 background pieces; common_pattern when at least 0.8 of the shared sequences are
  common; describes the declared background only, never a legal or merit judgement; hits are unchanged"

Rules: `no_hit` when neither `hit` nor `run_hit` (final flags); otherwise by `common_share`.
