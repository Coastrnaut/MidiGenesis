# Contract: `factory interleave`

```text
midigenesis factory interleave --plan PLAN.json --out DIR [--dry-run] [--cap-cells N] [--unattended]
midigenesis_ws factory interleave ...   (the same; CLI route available)
```

- Plans every run (pins `interleave` in each `run.json`) and writes `DIR/order.json` on first use.
- `--dry-run` prints `order sha256 <hex>`, then per run `run <name> label <label> plan sha256 <hex> cells <n>`, and
  sends nothing (exit 0).
- Otherwise it handles positions 1..N in order. For each position whose cell has no attempt, it sends that cell
  through its run's runner (one cell, jobs 1) and appends a line to `DIR/progress.tsv`.
- It prints one line per send (as `factory run` does) and a final `interleave <state> [code]: positions handled H of
  N (sends S)`.

Exit codes: 0 all positions done; 3 a cell open; 4 paused or cap; 5 stopped; 2 refused; 7 route unavailable.

Refusals (exit 2, nothing sent):
- `factory.interleave`: the plan shape, `--pilot`, or a bad `--cap-cells`;
- `factory.order_changed`: `DIR/order.json` differs from the recomputed order;
- `factory.mixed`, `factory.out_repo`, `study.*`: from a run's plan;
- `consent.required`: from the run whose position comes up (it halts at that position).

Records: `order {seed, position, order_sha256}`. Envelope parameters: `order_seed`, `order_sha256`.
