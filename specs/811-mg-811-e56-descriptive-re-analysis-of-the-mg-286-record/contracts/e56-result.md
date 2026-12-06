# Contract: E56 result (result.json via the runner)

- `outcome`: support | contrary | not_estimable (FR-007); `reason` when not support.
- `primary`: metric, estimate (ITT mean difference claude-tools minus claude-direct-mgl), interval (HL percentile
  bootstrap 95%), hodges_lehmann, itt {arm: rate}, per_protocol {arm: rate, difference}, n_units (prompts), mde
  `not_applicable: ...`; never `p_raw`.
- `secondary`: accepted_rate, a4, local pairing, census, x8, excluded, note "Claude and local never pooled or compared".
- `coverage`: one row per cell {id, status}.
- Files: cells.json, arms.json, x8.json (FR-008).
