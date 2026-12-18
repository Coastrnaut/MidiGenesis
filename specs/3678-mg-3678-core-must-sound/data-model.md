# Data model: MG-3678

- **Keymap (mg.kit.keymap/1)**: {schema, lanes {name: {shift int -127..127, ranges [[lo, hi]], keys [k], probed
  [[lo, hi]]?}}, note?, sources?}. Validation as review_evidence.read_keymap. Hash: sha256 of the canonical JSON.
- **Key state**: trigger = written key + shift; outside 0..127 silent; in keys or a range ok; outside every probed range
  (when probed is given) unknown; else silent.
- **Cell**: {track, key, velocity, cc7, cc11, shift} (+ gate_ticks for lengths); identity (track, key, velocity, cc7, cc11,
  gate_ticks).
- **Silent section**: {schema, keymap_sha256, keymap_sources, rule, silent_new, blocking_total, resolved_by_group_bound,
  split, lanes, by_reference, unknown_new, unknown_lanes, unresolved_new, unresolved_lanes, pairing, first, cells,
  receipts_cleared, blocking, codes, refused}: the Python silent_new dict.
- **Length section**: {rule, below, exempt_one_tick, lanes {track: {o_min, cand_min, below, exempt_one_tick, cleared}},
  cells, blocking, codes, refused}: the Python length_check dict.
- **Sound check result (mg.sound.check/1)**: {schema, status pass|fail|pending, reason?, keymap_sha256, mode
  relative|absolute, silent, lengths (relative mode), absolute {silent, unknown, lanes, unknown_lanes} (absolute mode)}.
- **Factory sound (in the step event and post.json)**: {status, keymap_sha256, silent, unknown, lanes}.
