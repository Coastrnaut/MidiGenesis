# Data model: replay (MG-670)

- ReplayTrack: index (0-based SMF chunk), name (track-name meta, may be empty), sha256 (64 hex of the chunk bytes), bytes.
- Replay: diagnostics, plan_sha256 (of the source bytes), seed, smf_sha256, tracks.
- TrackMismatch: index, name, recorded, replayed, kind (differs | missing | extra).
- Report (studio): source (file | workspace), file or revision, plan_sha256, seed, smf_sha256, tracks, build (this
  build), recorded_build and build_match (workspace mode; file mode `unknown`), expected {sha256?, recorded_file?},
  outcome (reproduced | not_reproduced | not_compared), mismatches, smf_sha256_matches (when a hash was expected).
