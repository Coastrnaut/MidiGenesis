# Data Model: MG-1306

## withheld.harmony (context JSON, present only when a bar is harmony-withheld)
- `bars`: "<a>-<b>", 1-based, the first and last harmony-withheld bar in the window.
- `chords`: number of chord entries left out (>= 0).
- `statement`: the fixed sentence of the spec (FR-002) with that range.

## ScopedContext (added)
- `withheldChords`: the same count.

## harmony row (SharedFieldRow)
- field `harmony`, covers = statement, count = chords; after the `withheld` row.

## Local exclusion marker (text only, never in a context)
- `Private track '<name>': not sent (<n> notes)`; regions: `Private part of '<name>', bars <a>-<b>: not sent (<n> notes)`.
