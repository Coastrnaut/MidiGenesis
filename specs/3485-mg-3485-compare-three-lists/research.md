# Research: MG-3485

## R1 Spelling without per-note spelling
- Decision: key and key changes stand for spelling (the score writer spells from them).
- Rationale: the song holds no per-note spelling; a key change is the only edit that changes spelling.
- Alternatives: comparing MusicXML output - would mix in layout and make the comparison depend on the score writer.

## R2 Ties
- Decision: count the bar lines inside each note (between its start and end); compare for notes whose start, length and
  track are unchanged.
- Rationale: a metre edit changes ties without changing the music; a moved note's tie change is part of the move.

## R3 Small timing tolerance
- Decision: a sixteenth of ticks per quarter (a 64th note), inclusive.
- Rationale: humanise-style nudges are smaller than a 64th; real moves are a 32nd or more.
- Alternatives: a fixed tick count - wrong at other resolutions.
