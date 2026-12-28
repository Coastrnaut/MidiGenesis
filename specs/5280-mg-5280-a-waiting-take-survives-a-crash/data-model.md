# Data model: stored recording

File `<studio data folder>/waiting-recordings/<id>.json`, `id` = 16 hexadecimal digits. Schema `mg.ws.waiting_take/1`.

| Field | Content |
|---|---|
| `schema`, `id`, `created` | as in the name; time in UTC |
| `decided` | true after Keep, until the song is safe |
| `song` | `title`; `workspace` (number of a song in a folder) or empty; `place` (folder or file; empty for a song never saved) |
| `track` | `id`, `name`, `notes_sha256` (its notes when the recording ended) |
| `start_tick` | where the recording starts |
| `tempo` | the tempo map it was played to |
| `input_lost` | the MIDI input was lost |
| `notes` | pitch, velocity, channel, start and length in ticks |
| `sha256` | check sum over everything else |

Not in it: keys, AI requests, the name of the MIDI device, other tracks.

## States

| From | To | When |
|---|---|---|
| none | waits | the recording ends with at least one note, before the review is shown |
| waits | waits | Keep refused, Go back, crash; "Use the armed track" writes the new track |
| waits | decided | Keep |
| waits | gone | Discard, or Delete in the list |
| decided | gone | the song with the notes is stored, saved or autosaved; or the person gives the unsaved song up |
| decided | offered, "may be in the song already" | the window ended before that |

## Rules

- A file is offered when no running window holds its lock, its song is opened for writing, and its check sum is right.
- Same song: the same `workspace` when it isn't empty, else the same `place`. With the same `workspace` at another place: offered only if the song isn't at the first place any more.
- Same track: `id`, `name` and `notes_sha256`. Otherwise MG-5279's rules for a track that is gone.
- A wrong check sum or a newer schema: named, not offered, not deleted.
- At most 100,000 notes in one file; a longer recording stays in the window only and says so.
