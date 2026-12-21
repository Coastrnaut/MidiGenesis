# Data model: MG-3782

**KeyRow**: `span` ("Song" or the section label), `startBar` (0-based), `bars` (0 = to the end), `declared`
(KeySignature in force at startBar: the last key change at or before it, else song.key), `estimated`
(optional KeySignature; empty = undefined), `reason` ("" | "empty" | "flat_distribution"), `mismatch` (bool; false
whenever `estimated` is empty).
Order: the song row first, then sections in song order.
