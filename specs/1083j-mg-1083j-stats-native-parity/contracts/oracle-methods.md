# Contract: new oracle methods (MG-1083j)

`mg_oracle_stats_methods <method> --in|--check FILE` for each method in data-model.md; output and exit codes as
MG-1047 (0 ok, 1 mismatch, 2 usage, 3 io, 5 refusal naming `<case>: <field>: <reason>`). `--list` prints 26 ids.
`--parity ROWS.json` accepts rows of the new methods unchanged.

Parity paths (product result of `studio stats ...`):
- association spearman: `estimate` -> rho; `n` -> n (x, y form); row form: `row/estimate` -> rho.
- association auc / cliff: `estimate` -> auc / delta.
- association cluster_mean_t: `test/t|df|mean|sd|clusters|p_two_sided|p_greater|p_less`.
- association kappa: `kappa/kappa|po|pe|n`.
- proportion paired: `odds_ratio/estimate`, `odds_ratio/interval` -> [low, high] (compared as two fields).
- proportion independent: `risk_difference/estimate`, `risk_difference/interval/0|1`.
- power design: `row/value` -> value.
