# Quickstart: MG-3690

1. Build Release (agent preset) and run `ctest --preset agent-ninja-release -R "^core\.factory_(interleave|run)$|^cli\.envelope$"`.
2. Expected: `factory_interleave_check: OK`. That check covers these cases:
   - the same seed gives byte-identical order.json;
   - another seed gives another order;
   - the records' positions match the order;
   - a capped run and its resume send every position once, in order;
   - a changed plan is refused with `factory.order_changed`;
   - the envelope parameters hold the order hash and its check passes;
   - a missing consent halts at its position.
3. Manual (mock arms, dev only): write a plan with two mock arms and pools of 3 cells, then run
   `midigenesis factory interleave --plan plan.json --out il --dry-run` and then without `--dry-run`. Then read
   `il/order.json` and `il/progress.tsv`.
