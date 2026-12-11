# Contract: `tests/test-rename-map.tsv`

```text
kind	old	new	feature
test	governance.r6_stats_parity	governance.stats_parity	MG-1165
label	r7_oracle_stats	oracle_stats	MG-1165
test	governance.r6_old_check	retired	MG-1087
```

Header line required; tab separated; sorted by `old`; read by `mg_ledger` only; no other file copies it.
