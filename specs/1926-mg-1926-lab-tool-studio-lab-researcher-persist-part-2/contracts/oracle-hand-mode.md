# Contract: `mg_oracle_metric_family hand <song.json>`

- Output: one line per family value, `<metric id>\t<value>` with the value in shortest round-trip form, or `unknown`.
- Exit 0 on success; exit 2 naming the file when it cannot be read or parsed.
- Test pass line: `oracle independence test: real list clean, 8/8 planted cases detected, hand-checked planted value: 2/2`.
