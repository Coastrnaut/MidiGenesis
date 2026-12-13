# Data model: A single-track MIDI file for hardware

| Item | Rule |
|---|---|
| Joined track | all events of all tracks; one end marker at the latest end |
| Conflict | channel, key, the two tracks and the tick of the later start |
