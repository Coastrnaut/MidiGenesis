# Quickstart: E06

1. Test (development fixtures, never of record):
   `ctest --preset agent-ninja-release -R "^research\.r6_e06$"` (simulated CLI and MCP, then a 4-pair dry run of the
   real entry on a planted root with the slot binaries).
2. Frozen case set check: `python -I -c "import sys; sys.path[:0]=['scripts/experiments','scripts/experiments/e06'];
   import json, analysis as a; print(json.load(open('scripts/experiments/e06/cases.json')) == a.make_cases())"` prints True.
3. Run of record (after MG-769, from a clean tree after merging main):
   `python -I scripts/experiments/run_experiment.py E06 --bin-root <main>/out/r6-evidence/<commit>`; outputs under
   docs/lab/engineering/rounds/round6/results/E-06/.
