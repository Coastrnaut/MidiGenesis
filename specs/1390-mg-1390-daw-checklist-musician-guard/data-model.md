# Data model: Leave muted tracks out of the exported song file

| Item | Rule |
|---|---|
| Excluded track | `file` null; `excluded` = `muted` when the option is on and the track is muted (also when it is empty); otherwise `empty` when it has neither notes nor controls |
| Song track count (`song.tracks`) | tracks in the written song file, with the conductor track |
| Place in the song file | option off: `index`. Option on: 1 + number of earlier entries whose reason is not `muted` |
| `index` and stem file number | the track's place in the project; never changes |

No stored format changes. `version` stays 3.
