# Quickstart: validate RP-162 Round 6 experiment preregistration

1. `python -I docs/lab/round6/tools/build_proposal.py` (regenerates ledger-proposal.json; must be idempotent).
2. `python -I docs/lab/round6/tools/validate_round6.py` -> `errors=0` (schema, DAG, batches, prompts, experiments, coverage).
3. `python -I scripts/quality_gate.py scan` -> 0 hits (after `git add`).
4. `git diff --stat HEAD -- src CMakeLists.txt CMakePresets.json tests .autonomy specs/*mg-*` is empty.
