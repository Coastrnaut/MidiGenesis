# Contract: song marks in a MIDI file

Text events (type 1). Only written with `--song-marks`.

| Text | Track | Time |
|---|---|---|
| `mg:chord {"bass":-1,"length":1920,"notes":[2,5,9,0],"roman":"i7","root":2,"symbol":"Dm7"}` | first | start of the chord |
| `mg:role 3 bass` | the part | 0; 3 is the MIDI channel counted from 1 |

A chord mark that breaks a rule of the data model gives the warning `import.chord_text_ignored`.
