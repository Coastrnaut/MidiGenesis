# Contract: a track's lane in a key map

`midigenesis_studio_core studio sound check`, `midigenesis factory post --keymap`, `scripts/experiments/review` (accept, experiment).

1. The map's and the song's dialect are known and differ: no lane for any track. `keymap_unused` and `reason` hold
   `the key map is for the industrial lanes, and this song is funk: no key was checked against it` (or the other way round). Status `pending`, unless `fail` for another cause.
2. An entry has exactly the track's name: this one.
3. An entry is exactly the track's lane code, in the song's dialect (both, if it isn't known): this one.
4. Exactly one entry has the track's number: this one.
5. Otherwise none: the notes are `unknown`, as today for a lane that isn't listed.

A number is all digits up to the first space or the end; `01` equals `1`.

| Track (funk song) | Map entries | Lane |
|---|---|---|
| 11 Chord chops guitar | GTR | GTR |
| 11 Chord chops guitar | 11 Made-up part | 11 Made-up part |
| 11 Chord chops guitar | 11 One, 011 Two | none |
| 09 Synth bass | BASS | none |
| 20 Tenor sax | SAX | none |
| 11 Chord chops guitar | 09 Picked bass, 11 Sequenced synth bass | none, map not used |

Exit codes stay: `--enforce` refuses `pending` with exit 7 and now adds the reason.
