# Contract: multiplicity registry

freeze.py
- `registry(entries) -> dict` (the registry document)
- `entry_family_problems(entry) -> [str]` (freeze-time refusals: no family on a contrast; family not `C\d\d-R\d+`;
  family not in moves; family on a non-contrast; support predicate with more than one p)
- `result_p_problems(result, entry, reg) -> [str]` (result-time refusals: unregistered p key, primary with more than
  one p, secondary p without id, adjusted key anywhere)
- `write(root)` also writes the registry and its record; `check(root)` compares it (exit 7 on mismatch).

stats.py
- `bh(cells, q=0.05)` cells (id, p or None) -> [{id, p, run, adjusted_p, rejected}] in input order
- `adjust_families(reg, raw) -> dict` (Holm per confirmatory family, BH per exploratory family; missing = not run)

run_experiment.py: `validate()` adds `freeze.result_p_problems`; a problem makes the result not_run (exit 5).
