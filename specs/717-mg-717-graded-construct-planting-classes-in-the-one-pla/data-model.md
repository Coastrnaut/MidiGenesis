# Data model: MG-717

- **ConstructRequest**: songId (string), construct (one of 9 names), level (0..5), seed (uint64).
- **ConstructResult**: output (Composition), label (Json).
- **Construct label** (`midigenesis.r6.planted_labels.v1`, `class: "construct"`): schema, class, generator_version,
  song_id, construct, level, seed, unit ("bar", "block", "note", "chord"), eligible, planted, units (array of input
  indices: bar/block numbers, chord indices or {track, note} pairs), changed (pitch_order), existing (motif_recurrence),
  input_sha256, output_sha256. Rule: planted = round_half_up(level x eligible / 5) (motif: min(level, eligible));
  level 0 -> planted 0 and output_sha256 == input_sha256.
- **Manifest** (`midigenesis.r6.construct_levels.v1`): schema, generator_version, seeds [3], levels [0..5],
  constructs [9], entries [{song_id, construct, input_sha256, eligible, planted [6][3], outputs_sha256}].
- **Freeze record** (`midigenesis.r6.construct_levels_frozen.v1`): manifest_sha256, frozen_on, deviations [{date,
  reason, old, new, e43_reference}]. Valid when file sha256 == manifest_sha256 (no deviations) or == last deviation new.
- Errors: construct.unknown, construct.bad_level.
