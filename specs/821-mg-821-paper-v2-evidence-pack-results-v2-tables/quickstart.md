# Quickstart: Results v2 tables

1. Tests: `ctest --preset agent-ninja-release -R "^governance\.r6_tables_(render|deterministic|all_outcomes)$"` ->
   `r6_tables_<case>: OK`.
2. Release (MG-826, after the evidence build): `python -I scripts/experiments/evidence.py claims holm`, then
   `python -I scripts/experiments/evidence.py tables`; the research lead pastes fragments from evidence-release/tables/.
