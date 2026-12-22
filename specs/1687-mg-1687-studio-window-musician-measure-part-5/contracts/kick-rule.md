# Contract: kick rule and v2 ids

- Metric id `groove.kick_bass_alignment_v2`, version 2, listed after every earlier registry entry.
- Metadata key `analysis.kick_keys` (see data-model.md). Without it and without kick-named drum tracks the v2 value,
  normalized value, confidence and unknown flag equal v1's.
- Unknown explanation: "no kick onset on a drum track (kick rule: ...)" or "no Bass-role track onset".
- `kickBassRelationshipV2(c, kickTrack, bassTrack, spanStart, spanEnd)`: v1 semantics with the kick rule.
- Not read by the CHART, lock statistics, composite weight profiles or genre ranges.
