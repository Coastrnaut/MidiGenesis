# Quickstart: MG-1153 validation

Prerequisite: a Release build of `mg_evidence` (agent preset `agent-ninja-release`, through the build token). Planted
fixtures only; never point the command at the holdout, the frozen bin-root, the freeze worktree or reserve-build files.

Run the feature tests:

```text
ctest --preset agent-ninja-release -R "^evidence\.r8_token_bound" --timeout 900
```

Expected: both tests pass and print `r8_token_bound: OK` and `r8_token_bound_refusals: OK`.

Manual spot checks (from `tests/evidence/token_bound/fixtures/`, see [contracts/token-bound.md](contracts/token-bound.md)):

| Usage fixture | Expected exit | Expected code / output |
|---|---|---|
| `pass.tsv` | 0 | report equals `expected-pass.json`; min margin row named |
| `one-fail.tsv` | 5 | `token_bound.row_fail`, names `r03` with a negative margin |
| `tie.tsv` | 0 | margin 0 |
| `cache-write-1h.tsv` | 5 | `token_bound.class_unpriced`, `cache_write_1h` |
| `size-tier.tsv` | 5 | `token_bound.class_unpriced`, `size_tier=long_context` |
| `fee.tsv` | 0 | B_ue includes the fee |
| `no-usage.tsv` | 0 | one row `no_reported_usage`, counted, not passed |
| `extra-q10.tsv` | 7 | `token_bound.extra_column`, `q10` |
| `missing-column.tsv` | 7 | `token_bound.missing_column` |
| `unended-lane.tsv` | 7 | `token_bound.lane_not_ended` |
| `overflow.tsv` | 7 | `token_bound.overflow` |
| `empty.tsv` | 7 | `token_bound.no_rows` |

Running the same `pass.tsv` twice gives byte-equal reports.
