# Quickstart: MG-739

1. Tests (no recorded evidence needed):
   `ctest --preset agent-ninja-release -R "^(governance\.r6_mgl_mine_diagnostics|governance\.r6_mgl_mine_diagnostics_redaction)$"`
   Expected: 2/2 pass.
2. Real-data run (needs a local copy of the listed recorded sources under DIR/.autonomy/evidence):
   `python -I scripts/experiments/corpus.py taxonomy --root DIR --json docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json --md docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md`
   Then the same command with `--check` prints `taxonomy: equal`.
3. Refusal: a record holding the canary makes the command exit 2 and write nothing (see the redaction test).
