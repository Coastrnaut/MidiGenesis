# Quickstart: validate MG-3622

1. Build `midigenesis` (agent-ninja-release, build token, below normal, -j 8).
2. `ctest --preset agent-ninja-release -R "^cli\.score_audit$"` -> passes; output ends with `score_audit_test: OK`.
3. By hand: `midigenesis midi-export tests/fixtures/chart/funk-002.mgchart --out ref.mid --dialect funk`, then
   `midigenesis suggest ... --reference-midi ref.mid --weights funk --json > s.json`, then
   `python -I scripts/experiments/review/score_audit.py s.json --midi ref.mid` -> exit 0, `"agrees": true`.
