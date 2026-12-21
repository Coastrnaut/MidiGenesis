# Contract: `studio lab rank --resolve FILE`

- FILE is the saved JSON answer of `studio lab rank` (the envelope or its `result`). `--pool`, or `--plan` with the seeds, and
  `--ranker` are given as for the saved run.
- Exit 0: `result` as in data-model.md, also when ranks are stale.
- Exit 5 `studio.validation.lab.rank_result`: not a rank result, a candidate with two ranks, a rank without a pool entry, or
  a saved result of another ranker.
- Reasons, first that applies: `not_in_pool`, `does_not_compile`, `song_changed`, `seed_changed`.
- Without `--resolve` nothing changes. The command only reads.
