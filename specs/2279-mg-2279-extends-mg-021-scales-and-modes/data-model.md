# Data model: MG-2279

**Moved note**: tick before, pitch before, tick after, pitch after.

**Warning text** (one per report or operation; empty when no note qualifies):
`transposing moves <n> note(s) out of the key: <up to 8 different pitches>[ and <k> more], first at bar <b>, outside <key>; move by scale steps to stay in the key, or keep the notes if they are meant`

A note qualifies when its pitch class is in the key at its tick before the move and not in the key at its tick after it.
