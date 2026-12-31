# Data model: Score notes follow the key signature

| Entity | Fields | Rule |
|---|---|---|
| Spelling | `fifths` (-7..7), `flats` (yes/no) | made from the key in force in the bar; `fifths` is 0 in the 14 scales that keep their names; `flats` decides only for notes the signature doesn't hold |
| Written name | letter, accidental, octave | letter and accidental sound as the note; the octave is that of the letter |
| Held note | its pitches and the Spelling of the bar in which it began | the Spelling isn't renewed at a key change |

Nothing is stored in a song.
