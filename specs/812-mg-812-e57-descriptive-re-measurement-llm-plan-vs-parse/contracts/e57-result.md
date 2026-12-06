# Contract: E57 result (result.json via the runner)

- `outcome`: support | contrary | not_estimable (FR-007); `reason` when not support.
- `primary`: metric, estimate (claude-direct-mgl realised-key satisfaction at seed 2026, ITT), interval (Wilson 95%),
  hint_stand_in {estimate, interval}, b, c, b_interval, c_interval, n_units (30), per_protocol, x8 {b_vs_p_text, c_vs_p_text, hint_stand_in_key_met}, grammar
  "current", mde `not_applicable: ...`; never `p_raw`.
- `secondary`: comparisons (counts), shuffled, random, key_misses, genre, by_construction {tempo, metre}, x8,
  excluded, note "Claude and local never pooled or compared".
- `coverage`: one row per LLM cell and stand-in run {id, status}.
