# Contract: baseline_tool / benchmark_audit.py
- `baseline_tool generate <repo>` → writes docs/benchmarks/round1-baseline.json; exit 0.
- `baseline_tool check <repo>` → regenerates restricted to frozen IDs; exit 0 if identical, 1 with `DIFF <path>` lines otherwise, 2 on IO/usage error.
- `python -I scripts/benchmark_audit.py [--check-stale]` → writes/verifies docs/benchmarks/round1-audit.md; exit 0/1/2.
