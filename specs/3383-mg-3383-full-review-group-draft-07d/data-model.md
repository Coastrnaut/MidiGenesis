# Data model: classification (match rows, only with a background)

- `label`: `common_pattern` | `near_copy` | `no_hit`
- `common_share`: number in [0, 1]; 0 when the row shares no sequence
- `sources`: [{`label`, `sequences`}] at most 8, by `sequences` descending, then label
- `sources_dropped`: int
- `rule`: the text of spec FR-006, word for word
- `sources` empty and `sources_dropped` 0 on a `no_hit` row

Rules: `no_hit` when neither `hit` nor `run_hit` (final flags); otherwise by `common_share`.
