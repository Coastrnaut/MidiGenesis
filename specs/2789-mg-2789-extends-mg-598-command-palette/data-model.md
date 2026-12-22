# Data Model: MG-2789

## PaletteHistory
| Field | Type | Rule |
|-------|------|------|
| recent | ordered list of entry ids | most recent first, unique, at most 10 (`kPaletteRecentCap`) |
| uses | map entry id -> count | count 1..9999 (`kPaletteUseCap`); at most 200 ids (`kPaletteUseIdCap`, lowest count dropped, ties by id) |

Operations: `recordPaletteUse(h, id)` moves id to the front of recent (dropping the 11th), increments its count (capped).
`encodePaletteHistory(h)` / `decodePaletteHistory(text)` round-trip; decode of anything invalid returns an empty history.
Ids that are empty or contain characters outside `[A-Za-z0-9_:/.-]` are never recorded.

Lifecycle: loaded at each palette open from settings; recorded and saved only after an entry runs (route returned true or a command was dispatched).
