# Quickstart: MG-3642

1. Build Release (`agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "chart_headroom"` runs the core, CLI and MCP cases on planted dev fixtures and
   checks the pinned output hashes.
3. By hand, on dev fixtures only:
   `midigenesis_ws studio chart headroom cur.mgchart --original tests/fixtures/chart/funk-002.mgchart --dialect funk
   --weights funk --witness w1.mgchart --verdict w1.verdict.json --json`
   Expected: `status` feasible or infeasible, one `terms` row per weighted term, `where` lists for terms with missing
   points; the input files unchanged.
4. Verdicts for real witnesses come from `python -I scripts/experiments/review/accept.py CONTRACT.json --bin-dir DIR`
   (stdout, one JSON per witness).
