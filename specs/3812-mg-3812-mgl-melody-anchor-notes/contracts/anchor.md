# Contract: ANCHOR

Text, any number of times (1 to 64) in a block `IN <SECTION>`, written by the formatter after THEME:

```text
TRACK LEAD { ENGINE search_dp_smooth; ROLE LEAD; REGISTER C4..C6;
  IN CHORUS { ANCHOR G4 AT BAR 1 LENGTH 1/4; ANCHOR D5 AT BAR 3 BEAT 2.5 LENGTH 1/8 VELOCITY 110 } }
```

JSON, in `tracks[*].overrides[*]`:

```json
"anchors": [{"pitch": "G4", "at": {"bar": 1, "beat": "1"}, "length": "1/4"}]
```

The song holds, for each anchor, a note of the track with that start, length and pitch; its velocity follows the section's dynamics.

| Mistake | Code | Place |
|---|---|---|
| starts or ends outside the section | `mgl.sem.range` | the anchor |
| pitch outside the track's range (the message names it) | `mgl.sem.range` | the anchor |
| velocity outside 1 to 127 | `mgl.sem.range` | the anchor |
| more than 64 anchors in a block | `mgl.sem.range` | the 65th anchor |
| start or length is no whole number of ticks | `mgl.time.inexact` | the anchor |
| beat outside its bar | `mgl.time.beat_out_of_bar` | the anchor |
| overlaps another anchor | `mgl.sem.contradiction` | the later anchor |
| ENGINE, THEME, PARAM, DENSITY, VARIATION or MUTE in the same block | `mgl.sem.contradiction` | the first anchor |
| drum or percussion track; section with ENDING HIT | `mgl.sem.contradiction` | the first anchor |
| no line joins the anchors within the leap limit (compile only) | `mgl.compile.engine_failed` | the first anchor |

A position in the text form carries line and column; both forms carry the JSON pointer `/tracks/i/overrides/k/anchors/n`.

Every refusal but the last is given by validation and by compilation; the last needs the harmony of the song, so only compilation gives it.
Nothing is generated after a refusal.
