# Quickstart: MG-778 (E13)

1. Build Release (slot): `cmake --build --preset agent-ninja-release` (through the build token).
2. Tests: `ctest --preset agent-ninja-release -R "^research\.r6_e13"` (2 tests).
3. Dry run on this checkout: `python -I scripts/experiments/run_experiment.py E13 --dev-bin build/windows-msvc-ninja/Release`
   gives `not_estimable` when the local recorded sources are absent, else the census (never of record).
4. After MG-769: `python -I scripts/experiments/run_experiment.py E13 --bin-root {main}/out/r6-evidence/<commit>`.
