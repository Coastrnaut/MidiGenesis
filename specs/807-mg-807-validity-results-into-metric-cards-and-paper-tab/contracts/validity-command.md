# Contract: `python -I scripts/experiments/evidence.py validity ...` (MG-807)

- `validity write --studio <midigenesis_ws>`: folds, writes results/validity/, re-renders metric-cards/, writes
  validity-summary.md; stdout JSON `{schema: "mg.r6.validity/1", outcome: "complete", folded: [...], refused: [...],
  not_run: [...]}`.
- `validity check --studio <exe>`: the chain check and a byte comparison of a fresh rendering; outcome `ok` or
  `stale`/`broken` with named findings; prints `r6_validity_cards_cite_results: OK` only on `ok`.
- `validity summary-check`: re-derives counts from the committed cards; prints `r6_validity_summary: OK (failing F,
  redundant R, undetermined U, untested T)` on equality.
- `validity test --studio <exe>`: self-test on a temporary root with planted results (scenarios US1-US3 and the four
  planted breaks of SC-004).
- Exit codes: 0 (a completed check, verdict in `outcome`), 2 usage, 3 io, 5 validation (malformed registry or result).
