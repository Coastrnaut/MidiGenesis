# Data model: MG-2992

- **SectionBoundary**: label, planned_bar (1-based), bars, boundary_bar (1-based, only when known), offset_bars (boundary minus planned), known,
  reason (no_notes, no_change_near; empty when known).
- **SectionBoundaryReport**: outcome (all_found, some_unknown, no_sections), sections (song order), changes (every bar of a change in the notes,
  1-based, ascending, the first sounding bar included), unnamed_changes (changes that no section took).

Rules: known means boundary_bar is in `changes` and |offset| <= 1; a change serves at most one section. Nothing is stored.
