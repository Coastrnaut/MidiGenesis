# Data model: MG-4193

SmfValueLimit (one per value the writer limited, in track order, then event order: controls, then notes):
- track: 0-based index in the song; printed 1-based
- trackName: the name, or the role name when empty (as the rewrite lines)
- kind: `program`, `controller`, `controller number`, `pitch bend`, `channel pressure`, `poly pressure key`,
  `poly pressure`, `velocity`, `release velocity`
- also `key` (a note's own key; number -1) and `program` for the track's own program (T016)
- number: the controller number (controller), the key (poly pressure), the note key (velocity kinds), else -1
- noteId: the note's id for velocity kinds, else 0
- tick, position (bar.beat.tick, 1-based bar and beat)
- value (as in the song), written (as in the file)
