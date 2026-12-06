# Quickstart: MG-777 (E14)

1. Build Release (slot): `cmake --build --preset agent-ninja-release` (through the build token).
2. Test: `ctest --preset agent-ninja-release -R "^research\.r6_e14$"`.
3. Dry run on this checkout: `python -I scripts/experiments/run_experiment.py E14 --dev-bin build/windows-msvc-ninja/Release`
   gives `not_estimable` with 21 coverage rows while no catalogued command reaches a provider (never of record).
4. After MG-769: `python -I scripts/experiments/run_experiment.py E14 --bin-root {main}/out/r6-evidence/<commit>`;
   evidence docs/lab/engineering/rounds/round6/results/E-14/result.md.
