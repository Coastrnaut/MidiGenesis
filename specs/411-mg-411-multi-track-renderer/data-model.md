# Data model: MG-411 Multi-track renderer

| Entity | Fields | Rules |
|---|---|---|
| DrawnNote (derived, not persisted) | paintIndex (0-based), layer (Ghost or Active), trackId, noteId, x, y, w, h (clipped view pixels) | One per drawn note rectangle in Ghost/Active layers; paint order = list order; trackId from the scene |
| LayerOrder (MG-407, from MG-409 `renderOrder()`) | layers back to front {trackId, visible, editable}, active | Hidden or absent tracks not drawn; active drawn last |
| Fixture text | header `mg.drawnNotes v1 <width>x<height> active=<id>` then one line per DrawnNote: `<paintIndex> <G|A> t<trackId> n<noteId> <x> <y> <w> <h>` | LF line endings, deterministic |

No persisted data and no migration.
