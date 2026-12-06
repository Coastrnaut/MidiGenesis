# Quickstart: MG-716

1. Build Release (slot: `agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "^(cli\.r6_brief_robustness|governance\.r6_brief_robustness_selftest)$"`:
   2 tests, both pass.
3. Manual run (Qt bin on PATH): `python -I scripts/experiments/validity.py robustness run --ws
   build/windows-msvc-ninja/Release/bin/midigenesis_ws.exe --out out/r6-robustness/report.json --work
   out/r6-robustness/work --briefs main-01` then `robustness check-report out/r6-robustness/report.json`.
4. Expected: the report lists 10 pairs for main-01 on the offline arm, each field with a verdict, and the mock rows
   labelled `mock`.
