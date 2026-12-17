# Quickstart: MG-3641

1. Write `batch.json` (`mg.suggest.score_batch.input/1`) naming dialect, weights, lead, O and the candidates with sha256.
2. Score and guard all candidates with one scorer start:
   `python -I scripts/experiments/review/accept.py --batch batch.json --bin-dir build/windows-msvc-ninja/Release`
3. Screen first, score only survivors: add `--guard-first`; refused candidates show `refused_by`.
4. Scorer only (no guards): `midigenesis suggest --score-batch batch.json --out report.json --json`.
5. Test: `ctest --preset agent-ninja-release -R "^cli\.chart_score_batch$"` (prints the 50-candidate timing).
