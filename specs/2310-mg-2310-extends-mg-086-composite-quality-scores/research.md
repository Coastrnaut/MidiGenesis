# Research: MG-2310

- Decision: read the song's GENRE from `Composition::metadata["mgl.genre"]` (MG-1396, set by the MGL compiler).
  Rationale: the only place a compiled song keeps it. Alternatives: re-parse the MGL text (not available for --plan pools).
- Decision: the warnings go into the existing `summary` array, not a new key. Rationale: no output schema, generated
  reference or interface-index change; the summary is already the human-readable part. Alternative: a `profile_warnings`
  array (needs a schema and reference regeneration; rejected).
- Decision: profile genre = name without a leading "range-" and a trailing "-v<digits>"; both sides lowercased with
  spaces and hyphens as underscores. Rationale: catalogued names are snake_case (e.g. lofi_hiphop, progressive_trance);
  songs may write "lofi hiphop" or "Lofi-HipHop". Alternative: exact compare (too many false warnings).
- Decision: warnings follow every existing line, so MG-1551's summary positions are unchanged.
