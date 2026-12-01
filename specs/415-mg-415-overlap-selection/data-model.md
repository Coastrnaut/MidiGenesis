# Data model: MG-415 Overlap selection

| Entity | Fields | Rules |
|---|---|---|
| PickEntry | noteId, trackId, text | text = "Note <id>, track <track>, <name> (<pitch>), ticks <start>-<end>, velocity <v>"; pitch name with octave, 60 = C4 |
| Pick state | entries (front-most first), index, additive, press x/y | open only while >= 2 editable unselected candidates were hit; closes on accept, cancel, setScope, syncSelection, new press elsewhere |
| GestureResult::Kind | + Ambiguous (entries in `picks`) | Ambiguous never carries an edit |

Codes: pianoroll.pick_stale (accepted note missing / out of scope), pianoroll.no_pick (accept with no open list).
