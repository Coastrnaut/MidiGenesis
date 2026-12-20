# Data model: MG-1967

- **ActivityCell**: track (TRACK name), section (name), sectionIndex (0-based position), planned (`playing` | `silent`),
  reason (`""` | `muted` | `not_in_sections` | `below_energy_entry`), density (double, 1 when absent), engine (bool: an
  ENGINE cell), notes, onsets, carried, unthinnedNotes (optional, only for density < 1 on ENGINE cells), violation
  (`""` | `silent_cell_sounds` | `density_zero_sounds` | `density_not_thinned`).
- **ActivityReport**: seed, cells (track-major, sections in order), diagnostics, ok; violations() = cells with a code.
