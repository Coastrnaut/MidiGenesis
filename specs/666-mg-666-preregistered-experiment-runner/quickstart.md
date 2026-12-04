# Quickstart: Preregistered experiment runner

1. Build Release in the slot; then `ctest --preset windows-msvc-release -R "^(governance\.r6_|core\.r6_stats_parity_reference)" -j 8`.
2. Dry run of a planted entry (tests do this on a planted root):
   `python -I scripts/r6/run_experiment.py E93 --root <planted> --dev-bin build/windows-msvc/Release --dry-run`
   → `outcome: support`, files in `<planted>/out/r6-dry/E-93/`.
3. Registered run (experiment features, after R6-230):
   `python -I scripts/r6/run_experiment.py E04 --bin-root <main>/out/r6-evidence/<commit> --evidence-dir .autonomy/evidence/<MG>`
   from a clean committed tree; wrong builds are refused as `not_run: wrong_build` (exit 7).
4. Frozen file: `python -I scripts/r6/runner/freeze.py --check`.
