# Quickstart: v4 target check range gate is parent-relative

1. Build the targets (through the build token): `midigenesis` and `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "^analysis\.fault_range_parent_relative$"`: passes (AC-1..AC-3).
3. Regression: `ctest -R "^analysis\.fault_|^cli\.fault_check$"`.
4. AC-4: rescore the 165 v1 parents with `target score --rules <locked rnb> --genre funk --json` before and after (the
   combined §9 rerun record in MidiGenesis-tmp/chart2) and compare the reports.
