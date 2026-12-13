# Data model: Chord symbols come back from a MIDI file

| Item | Rule |
|---|---|
| symbol, roman | text of at most 64 bytes |
| root | 0 to 11 |
| bass | -1 to 11; -1 is the root |
| notes | at most 12 numbers from 0 to 11 |
| length | more than 0 ticks |
