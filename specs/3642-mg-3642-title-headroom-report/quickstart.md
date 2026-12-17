# Quickstart: MG-3642

1. Build Release (`agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "chart_headroom"` runs the core, CLI and MCP cases on planted dev fixtures and
   checks the pinned output hashes.
3. By hand, on dev fixtures only:
   `midigenesis_ws studio chart headroom cur.mgchart --original tests/fixtures/chart/funk-002.mgchart --dialect funk
   --weights funk [--parent p.mgchart] --witness w1.mgchart --verdict w1.verdict.json --json`
   Expected: `use` "triage only; F19 decides credit", `status` passing_witness, no_passing_witness or no_witness with
   `status_basis` heuristic and `proven_bound` none, one `terms` row per weighted term, twelve guards per witness with
   `first_unresolved_guard`, `ceilings` with assumptions; the input files unchanged.
4. Verdicts for real witnesses come from `python -I scripts/experiments/review/accept.py CONTRACT.json --bin-dir DIR`
   (stdout, one JSON per witness).
