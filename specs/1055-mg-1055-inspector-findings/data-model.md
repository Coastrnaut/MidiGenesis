# Data model: MG-1055

- **InspectorFindings**: `std::vector<analysis::Finding>` for one published song (MG-1054 record).
- **Hanging-note finding**: code `note.hanging`, hard, status violated (or not_estimable without import report),
  location at the note, extra `repair {kind set_end, note_id, from_end, end_tick, text}`.
- **Register clash finding**: code `register.clash`, advisory, status violated, location at the section with
  track = first track of the pair, extra `{tracks [a, b], overlap_semitones, low, high, co_sounding_share}`.
- **Selection view**: findings filtered by an `InspectorSelection`; counts per severity.
