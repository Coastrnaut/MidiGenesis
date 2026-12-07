# Data model: MG-924

- **FileMap**: ordered map relative path -> bytes (paths sorted by byte order, as Python `sorted`).
- **Generated**: `files` (FileMap) and `groups` (group name -> list of relative paths in plan order, each item's paths
  sorted); dev adds group `worked_example`.
- **Passage note list** (`mg.theory.notes/1`): passage_id, ppq 480, meter [4,4], bars, voices [{name, rank, profile,
  range [lo,hi], notes [{tick, dur, pitch}]}], chords [{roman, root_pc, pcs, bass_pc, seventh_pc, symbol, tick, dur}],
  phrase_ends, key ({tonic_pc, mode} or null).
- **Label** (`mg.theory.fixture_label/1`): seed, kind (rule | key | contradiction | worked_example), texture,
  construction_key, length_bars, construction, expected [mg.theory.finding/1], expected_absent, rules_not_applicable,
  hard_negative, reading_dependent, rejected_draws, search_restarts, definitions_sha256,
  derived_from_existing_piece false, passage_id, split, files {smf, notes, mgl|null}, mgl_reason.
- **Finding** (`mg.theory.finding/1`): rule_id, subtype, definitions_sha256, tracks, voices, bar, beat (float), tick,
  severity, evidence, label_source.
- **Set hash**: sha256 of the concatenated lines `<path> <sha256>\n` in sorted path order.
- Validation: a rule passage is accepted only when the detector's match keys equal the construction's (multiset).
