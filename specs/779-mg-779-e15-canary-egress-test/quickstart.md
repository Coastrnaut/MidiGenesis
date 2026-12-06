# Quickstart: MG-779 (E15)

1. Build Release (slot): `cmake --build --preset agent-ninja-release` (through the build token).
2. Test: `ctest --preset agent-ninja-release -R "^research\.r6_e15$"`.
3. Dry run on this checkout: `python -I scripts/experiments/run_experiment.py E15 --dev-bin build/windows-msvc-ninja/Release`
   measures arm A and gives `not_estimable` with the flow and mock units in coverage (never of record).
4. After MG-769: `python -I scripts/experiments/run_experiment.py E15 --bin-root {main}/out/r6-evidence/<commit>`;
   evidence docs/lab/engineering/rounds/round6/results/E-15/result.md.
