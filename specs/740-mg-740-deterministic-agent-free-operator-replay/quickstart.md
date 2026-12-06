# Quickstart: MG-740

1. Build Release; `ctest -R "^(governance\.r6_operator_replay_identity|governance\.r6_operator_replay_detects|cli\.r6_operator_replay)$"`: 3 tests pass.
2. Manual: record a session with `op studio ... --session demo --bin <bin>` (always with `--clock` and `--seed`), then
   `python -I scripts/experiments/studio.py replay out/r6-operator/demo/transcript.jsonl --fresh out/r6-replay/demo`.
3. Expected: `result.outcome` `replayed`, `identity_evidence` true, every step `identical`; `replay-report.json` in the
   fresh folder.
