# Contract: sent names

`SentTrackNames(song)`; `at(index)` is the name a request uses for the track at that place; `songName(name)` turns the name in an answer into the name in
the song. A name that no track has is returned unchanged, so the existing refusal ("the track does not exist") stays.

| Name in the song | Number | Sent |
|---|---|---|
| `Lead` | 3 | `Lead` |
| `Lead` + line break + `- Organ` | 3 | `Lead - Organ #3` |
| line break only | 3 | `track #3` |
| 5000 letters | 3 | the first 61 letters, ` #3` |
| `Lead #3` (plain, number 9) beside `Lead` + line break (number 3) | | `Lead #3` and `Lead #3 #2` |

Default instruction of a right-click action: `<Regenerate, Vary or Revise> <selection, section or track>: bar 5 (bass)` or
`...: bars 5-8 (bass, drums)`; the roles once each, in the order of the tracks.
