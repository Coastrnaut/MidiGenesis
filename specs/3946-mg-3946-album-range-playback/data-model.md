# Data model: MG-3946

| Item | Source | Rule |
|------|--------|------|
| Track song | `AlbumService::exportInputs(head album)[pos].score` | none: "Track <id> has no music yet" |
| Boundary rows | `analysis::boundaryReport(song).boundaries` | "<k>. <kind> boundary at bar <b>" [+ ": <before> to <after>"] + ", novelty <value to 2 decimals>" or ", no novelty reading" |
| Empty list lines | - | "Select an album track to list its boundaries." / "No album yet" / "No boundaries in track <id>" |
| Play range | `analysis::boundaryPlayRange(song, report, k)` (around 2) | first/last bar, start/end seconds, clamped |
| Excerpt | `analysis::boundaryExcerpt(song, range)` | loaded as candidate audition "album-boundary" |
| Range length | `end_seconds - start_seconds` | the stop point |
| Status (playing) | "Playing boundary <k>: bars <first> to <last> of track <id>." [+ " (clamped at the song's edge)"] | |
| Status (taken over) | "Stopped: another part of the studio is using the player." | stop watch ends |
| Status (refused) | "Not played: no audio output device is available. Connect or turn on an audio output, then select the boundary again." | nothing loaded |
