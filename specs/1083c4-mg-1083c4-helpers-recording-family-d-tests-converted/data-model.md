# Data Model: MG-1083c4

- **Planted run folder**: manifest.json (studio_calls, recorded_inputs {count, index, index_sha256, run_id}),
  result.json (outcome, secondaries[0] {read_back, listed}), attempts.jsonl (call lines: seq, program, args, exit,
  envelope_sha256), the recorded index (one line per call: path, call, seq, run_id, sha256, argv, exit),
  recorded/call-NNNN.json, stats-inputs/*.json.
- **Assertion id**: RS-001.. (compiled, parts a and d), RR-001.. (residual, parts b and c); one per old `expect`.
- **Runner mutant**: name, literal replaced in run_experiment.py, tests expected to fail; tree = scratch clone commit.
- **Paired mutant**: name, the same hand-written expected value changed in the old and the new source.
