# Quickstart: MG-3647

Prerequisite: a folder with `midigenesis.exe` and `mg_evidence.exe` (prototype or Release build).

1. `set MG_BIN_DIR=<bin>` and run `python -I -B scripts/experiments/review/tests/coverage_test.py`. Expected: exit 0;
   the five fixture cases (lead changed, lead untouched, empty scope, no-op, refused), the merge case and one real Morph
   run on the funk-002 dev fixture pass.
2. Through CTest after a build: `ctest --preset agent-ninja-release -R core.experiment_coverage`.
3. Manual check: run `morph.py` on a dev chart with `--lane BASS --lead CLAV --coverage-out cov.json`; stderr shows
   `LEAD-NOT-TESTED CLAV` and `cov.json` lists the expected lanes with BASS tested.
