# Data model: MG-1607

- **ImportKind** (read output, never stored): kind (one of controller, controller_duplicate, pitch_bend, channel_pressure, poly_pressure,
  program_change, sysex, meta_<type 0-127>, unmatched_note_off, zero_length_note, dangling_note_on), kept >= 0, folded >= 0 (0 today), dropped >= 0,
  places: list of (file track 0-based, tick), at most 20 printed, then "and N more". Only kinds with kept + folded + dropped > 0 appear; fixed order
  as listed.
- **Notation note** (`import.notation_inferred`, an open note): key name and source (`from the file` | `estimated from the notes`), meter N/D and
  source (`from the file` | `default, the file names none`), spelling (`sharps` | `flats`) from the key's signature (0 or more sharps: sharps).
- **Limit message**: "<what> <actual> <unit>, limit <limit> <unit>"; "more than <limit>" when the count stops at the limit.
