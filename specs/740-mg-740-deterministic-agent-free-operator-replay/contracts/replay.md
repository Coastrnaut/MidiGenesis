# Contract: `op replay` (MG-740)

```
python -I scripts/experiments/studio.py op replay --session S [--sessions D] [--root R] [--bin DIR] [--fresh DIR] [--cross-build]
python -I scripts/experiments/studio.py replay <session>/transcript.jsonl [--fresh DIR] [--bin DIR] [--root R] [--cross-build]
```

Result (`mg.r6.operator/0` envelope, `result`): the replay report (data-model.md). Exit codes (R6-061 table):
- 0: replay ran; `result.outcome` `replayed` or `replay_mismatch` (a mismatch is a verdict, not an error).
- 3: no session / transcript (`op.io.no_session`).
- 7: `op.replay.unverified` (chain not verified or version 0, nothing run), `op.replay.build_mismatch` (another build
  without `--cross-build`, nothing run), `op.replay.fresh_not_empty` (given --fresh is not new or empty).
- Per step (verdict, not exit): `op.replay.provider_refused`, `op.replay.template` (step refused, reported as mismatch).

Tests: `governance.r6_operator_replay_identity` (pass line `r6_operator_replay_identity: OK`),
`governance.r6_operator_replay_detects` (`r6_operator_replay_detects: OK`), `cli.r6_operator_replay`
(`cli.r6_operator_replay: OK`).
