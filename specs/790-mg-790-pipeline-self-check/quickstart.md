# Quickstart: Pipeline self-check

1. Build Release (slot `agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "^(governance\.r6_selfcheck_preflight|governance\.r6_selfcheck_postflight|governance\.r6_selfcheck_planted)"` passes.
3. By hand: after `run-all --dev-bin <bin> --out out/r6-pipeline/x`, `python -I scripts/experiments/evidence.py selfcheck
   out/r6-pipeline/x --dev-bin <bin>` prints outcome `pass`.
