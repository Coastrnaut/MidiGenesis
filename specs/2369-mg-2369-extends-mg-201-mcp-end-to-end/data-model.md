# Data Model: MG-2369

## Validation result (both routes)
- ok: boolean; diagnostics: list of at most 100; flags: optional (MG-1982)
- diagnostic: severity, code, message, path ("" when none), line (0 when unknown), column (0 when unknown), hint
  (when present), fixes (when present)

## Page (score.notes, score.harmony, score.sections)
- offset, limit, total, next_offset (-1 at the end), items
- Invariant: concatenating pages from offset 0 while next_offset >= 0 gives the one-page items, each once, in order.
- Bar window: from_bar..to_bar inclusive; an item belongs to the window of the bar its start falls in.
