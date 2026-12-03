# Research notes: MG-428 Playhead synchronization

Sources: S664, S665 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S664 Ableton Live 12 manual 6.2/6.3/6.6 | Follow keeps the song position in view; editing, horizontal scrolling or clicking the ruler pauses it; stopping/restarting playback or clicking resumes it; clicks set the play position; a loop brace marks the loop | Suspend follow on manual horizontal navigation; resume on F, seek or playback start | Always follow; timed resume | `core.pianoroll_playhead`, `test_layered_roll_playhead` |
| S665 Logic Pro X help, Catch modes | Catch makes the view follow the playhead; it can switch on when playback starts or the playhead moves; Scroll in Play centres the playhead | Playback start and seek re-arm follow and bring the playhead into view; paging by default | Centred continuous scrolling | `core.pianoroll_playhead` |

Design notes (project decisions):

- The MG-512 transport stays the only owner of position, play state and loop; the roll converts with the song's tempo
  map (exact MG-513 conversions) and only sends seek/loop requests. Only the song owner moves the roll's playhead.
- Playhead updates are display-only: RollTransportBridge reads the snapshot on state changes and on a 33 ms display
  timer while playing; the roll's setPlayhead never touches the gesture, the edit sink or the song.
- Keys: F follow, G seek to the note cursor (Ctrl+Shift+Home was already MG-419 "extend to first"), Ctrl+L loop the
  selection, Ctrl+Shift+L clear the loop, Shift+double-click seek to the pointer.

## Limits

- No real audio-device run: tests use the logical transport (no device); watching the playhead against audible output
  is owner validation and not claimed.
