# Quickstart: MG-802

1. `ctest --preset agent-ninja-release -R "^research\.r6_e46$"` -> passes (simulated CLI + dry run of the real entry on
   the smoke grid).
2. Run of record after MG-769 (through MG-786), outside ctest on a machine with no other timed work started by the
   agent: `python -I scripts/experiments/run_experiment.py E46 --bin-root <main>/out/r6-evidence/<commit>`.
