# Quickstart: MG-1261

1. Build Release; regenerate the committed cycles with `lab_tool run` for each brief (done once for the group).
2. `ctest --preset agent-ninja-release -R "catalog\.(lab_no_effect|discovery_lab)"` - all pass.
3. In `docs/lab/cycles/c03_drums_electronic/report.md` the new section lists -002 and -003.
