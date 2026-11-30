# Quickstart: MG-297 Offline release regression

Prerequisites: the project toolchain (MSVC, CMake presets, Qt 6, Python 3) as for `scripts/run-gates.ps1`.

1. Fast checks (default CTest after a Release build):
   `ctest --preset windows-msvc-release -R "offline_probe|evidence_map|offline_smoke"`
   Expected: 5 tests pass; the self-test prints `offline_probe selftest: OK`.
2. Evidence map of the current tree: `python -I scripts/evidence_map.py check` — lists unmapped (pending) IDs,
   exits 0 unless a passed feature's evidence is broken.
3. Full regression (opt-in, ~tens of minutes):
   `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/release_regression.ps1`
   Expected: `release regression: clean`; run directory with 11 step logs, `manifest.json`,
   `offline-smoke.json` (verdict `offline`), `evidence-map.json/.md`.
4. Final release run after every merge: add `-RequireCompleteMapping`; expected 165/165 mapped.

See [contracts/release-regression-cli.md](contracts/release-regression-cli.md) and [data-model.md](data-model.md).
