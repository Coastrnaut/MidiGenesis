# Quickstart: MG-786

1. `python -I scripts/experiments/evidence.py check` -> `"outcome": "complete"`, exit 0.
2. `python -I scripts/experiments/evidence.py run-all --dry-run` (twice) -> identical plan bytes.
3. Development run (never of record): `python -I scripts/experiments/evidence.py run-all --only E13 --dev-bin
   build/windows-msvc-ninja/Release`.
4. Tests: `ctest --preset agent-ninja-release -R "^governance\.r6_pipeline_(plan|order|not_run|reuse)$"` -> 4 pass.
5. After MG-769: `run-all --dry-run` on the evidence build -> `.autonomy/evidence/MG-786/pipeline-dry-run.json`.
