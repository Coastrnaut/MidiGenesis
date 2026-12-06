# Quickstart: Automatic preregistration-deviation report

Prerequisites: a Release build (the runner tests use midigenesis and midigenesis_studio_core) and Python 3.

1. The planted classes: `ctest --preset agent-ninja-release -R "^governance\.r6_deviation_planted$"`. Expect
   `r6_deviation_planted: OK`. Each of D1-D10 is found with its class, the extras give X1-X6, and clean gives none.
2. The runner integration: `ctest --preset agent-ninja-release -R "^governance\.r6_deviation_report$"`. Expect
   `r6_deviation_report: OK`.
3. Both, by acceptance regex: `ctest --preset agent-ninja-release -R "^(governance\.r6_deviation_report|governance\.r6_deviation_planted)"`.
4. By hand on a dry run folder: `python -I scripts/experiments/run_experiment.py deviations out/r6-dry/E-NN --write`,
   then `python -I scripts/experiments/run_experiment.py deviation-summary out/r6-dry/E-* --out out/deviation-summary.md`.
5. The existing runner tests stay green: `ctest --preset agent-ninja-release -R "^governance\.r6_(runner|stats_parity|claim_table)"`.
