# Data Model: MG-1306

## withheld.harmony (context JSON, present only when a bar is harmony-withheld)
- `bars`: 1-based contiguous runs of harmony-withheld bars in the window, joined by ", " (for example "2-4, 7"); a
  single bar is written alone.
- `chords`: number of chord entries left out (>= 0).
- `statement`: the fixed sentence of the spec (FR-002) with that range.

## ScopedContext (added)
- `withheldChords`: the same count.

## harmony row (SharedFieldRow)
- field `harmony`, covers = statement, count = chords; after the `withheld` row.

## Local exclusion marker (text only, never in a context)
- `Private track '<name>': not sent (<n> notes)`; regions: `Private part of '<name>', bars <a>-<b>: not sent (<n> notes)`.
