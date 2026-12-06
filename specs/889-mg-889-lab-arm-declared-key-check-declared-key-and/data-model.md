# Data model: MG-889

`key_report` (only with `--key-report`):

| Field | Type | Rule |
|---|---|---|
| declared | string or null | the constraint set's key as `constraint_set.key` states it |
| stored | string or null | the realised song's key signature; null when the song does not declare one |
| notes_only | object | the MG-736 canonical key result (KeyMode::NotesOnly, kk, duration) |
| pc_histogram | array of 12 numbers | duration share per pitch class C..B over pitched tracks, 6 decimals; all 0 without pitched notes |
| mode_agrees | boolean or null | declared scale == estimated scale; null if either missing or the estimate is undefined |
| tonic_agrees | boolean or null | declared tonic == estimated tonic; same null rule |
