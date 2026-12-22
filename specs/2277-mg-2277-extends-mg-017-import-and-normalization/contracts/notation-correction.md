# Contract: correctNotation (MG-2277)

`CorrectionOutcome correctNotation(Composition& song, const NotationCorrection& correction)`

| Input | Result |
|-------|--------|
| key set, valid | key replaced, keyDeclared = true; later key changes unchanged |
| meter set, every later meter change, key change and section start/end on a bar start at the same tick | opening meter replaced; items re-anchored to the bar at the same tick |
| meter set, some item's tick not a bar start | refused `notation.would_move`, "The corrected meter would move <item> at bar <n>; nothing was changed." |
| tonic outside 0..11 or unknown scale | refused `notation.bad_key` |
| meter out of range | refused `notation.bad_meter` |
| nothing differs | applied, changed = false, "The song already has this notation; nothing was changed." |

Never changed: notes, tempo changes, chord events, tracks, metadata.
