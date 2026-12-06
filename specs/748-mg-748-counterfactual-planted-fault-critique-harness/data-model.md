# Data model: MG-748

- **CritiqueFaultRequest**: song_id, class (one of the six), size (2 | 8), seed.
- **CritiqueFaultLabel** (`midigenesis.r6.critique_fault_labels.v1`): schema, version (1), song, class, size, seed,
  track, track_index, track_id, bar, bar_last (1-based inclusive, bar_last - bar + 1 = size), section, edits
  `[{id, field, from, to}]` (field pitch | velocity | duration | added), input_sha256, output_sha256. Validation:
  at least two edits; every edit inside [bar, bar_last] on the labelled track.
- **MappingRow**: class, metrics (registered ids, >= 1), guard_facts (names from stepwise_share,
  strong_beat_chord_tones, register_overlap; may be empty).
- **GuardBand**: fact, min (optional), max (optional); a value outside is a finding.
- **Finding**: metric, bar (1-based), bars (>= 1), track_index (-1 = all tracks).
- **ArmPairResult**: status (scored | not_applicable), mentioned, persisted, baseline (0..1, 6 decimals),
  findings_counted, points_away, label (offline | mock), cost_usd (0).
- **PairResult**: class, size, status (scored | skipped), reason (skips only), label, arms {arm: ArmPairResult}.
- **ArmSummary**: arm, label, pairs, mentioned, recall, persisted, persistence_rate, mean_baseline, points_away
  (mock adds carry_through).
- State: none persisted; faulted songs live in memory only.
