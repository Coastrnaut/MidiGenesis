# Research: MG-2531

## Source of bar counts and track references

- Decision: expose the scoped context builder's own `songBars` and `trackRefs` as `contextSongBars()` and `contextTrackRefs()`.
- Rationale: the listing must use exactly the bars and names the context uses; a copy could drift.
- Alternatives: recompute in the new file (drift risk); add the song length to the context JSON (changes payload bytes and
  goldens, refused by FR-006).

## Cross-check input

- Decision: `checkExcludedBars(listing, context, songBars)`: outside-selection rows must equal the song bars outside
  `context.scope` exactly; no listed bar may hold a note (the first number of each note row is the 0-based start bar) of the
  listed track, or of any track for outside-selection rows.
- Rationale: the context is what is sent; the song bar count is the only fact the context does not state.

## Display

- Decision: one text line from the rows (FR-004); the payload inspector dialog (src/gui, slot 8) shows it in a later split.
