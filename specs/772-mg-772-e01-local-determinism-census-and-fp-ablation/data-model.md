# Data model: MG-772 (E01)

- Unit: `{unit, kind: engine_fixture|r6_song, file, seed}`.
- Realisation: `{unit, seed, arm, status: observed|excluded:<reason>, sha256}`.
- Mismatch: `{unit, seed, arms: [a, b], sha256: [a, b], track, track_name, event_index, tick, events: [a, b]}`.
- Hash table file hashes-<configuration>.tsv: header lines `# configuration`, `# compiler`, then `unit\tkind\tseed\tsha256`.
- Result: outcome, primary {metric, estimate, n_units, mde}, secondary {repeat_identity, fp_fast_identity,
  metric_identity, mismatches_by_engine, rt_c20_1}, coverage.
