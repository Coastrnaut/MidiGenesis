# Data model: MG-414 Explicit multitrack edit

| Entity | Fields | Rules |
|---|---|---|
| Multi-track EditScope | mode MultiTrack, tracks (ascending), excluded {trackId, reason} | reasons: not_chosen, hidden, not_editable, track_locked, unknown_track; token "multi:<id>,<id>"; empty scope token "multi:" |
| Chosen tracks | ascending unique track IDs | transient editor state |
| Confirmed token | string | bulk edit (trackCount > 1) in MultiTrack mode requires confirmed == scope.token(); else pianoroll.scope_unconfirmed |
| Scope description | text | "Multi-track edit: N tracks: <id> <name>, ... Not included: <id> <name> (<reason>), ..." |
| Edit description | text | "<label>: <k> in track <id> <name>, ..." per track ascending |
| Keyboard edits | Up/Down +-1 semitone, Shift+Up/Down +-12, Left/Right +-ppq ticks, +/- velocity +-8, Ctrl+A select all, Enter confirm | each press <= 1 edit, clamped |
