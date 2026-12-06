# Contract: scripts/experiments/evidence.py

- `python -I scripts/experiments/evidence.py results write` -> writes results/registry.json and registry.md; exit 0, or 1 when
  the registry has problems (files still written so the problems are visible).
- `... check` -> exit 0 when both files equal a fresh build and there are no problems; 1 otherwise, one line per
  missing entry, changed outcome or problem.
- `... self-test` -> synthetic root; exit 0 and `evidence self-test: OK`.
- `... test` -> self-test then check; prints `r6_results_registry: OK` on success.
