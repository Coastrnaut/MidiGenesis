# Contract: new oracle methods (MG-1083k)

`mg_oracle_stats_methods <method> --in|--check FILE` for each method in data-model.md; output and exit codes as
MG-1047 (0 ok, 1 mismatch, 2 usage, 3 io, 5 refusal naming `<case>: <field>: <reason>`). `--list` prints 32 ids.
`--parity ROWS.json` accepts rows of the new methods unchanged.

Parity paths (product result of `studio stats ...`):
- paired, `test: permutation`: `test_result/p_two_sided` -> p_two_sided; `test_result/n` -> n; `test_result/mean` -> mean.
- power design `mcnemar`: `row/power` -> power; `row/n` -> n.
- power designs `wilson_halfwidth`, `newcombe_halfwidth`, `spearman_halfwidth`: `row/value` -> value.
- association with `songs`: `known_groups/auc/estimate` -> auc; `known_groups/cliffs_delta/estimate` -> cliffs_delta;
  `known_groups/auc/n_units` -> n_units.
