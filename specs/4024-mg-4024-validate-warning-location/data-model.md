# Data model: MG-4024

**Place** (part of a message, not stored):

| Field | Meaning | Rule |
|---|---|---|
| lane | the track's name | absent when it isn't about one track |
| section, section_bar | section and its bar, from 1 | only with `song_bar`; missing for a pickup |
| song_bar | first bar in the song | 1 or more, 0 for a pickup; absent with a `bar_reason` |
| tick | start of what the message names (note or bar), else of the construct | 0 or more; absent with a `bar_reason` |
| places | number of places | 1 or more when `song_bar` is there |
| scope | `construct`, `track` or `song` | always there |
| bar_reason | why bar and tick are missing | `whole_song`, `not_played`, `plan_has_errors`, `list_cut`; only when `song_bar` is absent |
| line_reason | why the line is missing | `json_plan`, `list_cut`; only when line is 0 |
| names | whose bar the message counts | kind `theme` or `harmony`, name, `own_bar`; only when it isn't the song's |

A place that the check handed over is never replaced by one that was worked out.
