# Data model: stored recording

File `<local application data folder of the studio>/waiting-recordings/<id>.json` (`studioAppLocalDataFolder()`, beside `recovery.mgj`; not the roaming folder), `id` = 16 hexadecimal digits. Schema `mg.ws.waiting_take/1`.

| Field | Content |
|---|---|
| `schema`, `id`, `created` | as in the name; time in UTC |
| `state` | `waits`, `kept` (in the song, which isn't safe yet) or `done` (only the deletion is left) |
| `kept_as` | with `kept`: `played`, or `quantized` with grid and strength |
| `song` | `title`; `workspace` (number of a song in a folder) or empty; `place` (folder or file; empty for a song never saved); `recovery_mark` (16 random hexadecimal digits that also stand in the recovery file of its window) |
| `track` | `id`, `name`, `notes_sha256` (its notes at the last change before the recording ended) |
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
| waits | kept | Keep, written before the notes go into the song |
| kept | waits | Keep refused, or the folder gives the notes back |
| waits | gone | Discard, or Delete in the list; `done` when the file can't be deleted now |
| kept | gone | the song is stored as a version or saved as a file, also after Undo; or the person gives the unsaved song up; `done` when the file can't be deleted now |
| kept | gone, without a word | at an opening, when all kept notes are in the track |
| kept | waits, offered | at an opening, when they aren't |
| done | gone | at the next start; never offered |

## Rules

- A file is offered when its state isn't `done`, this window has got its mark, its song is opened for writing, and its check sum is right.
- Same song: the same `workspace` when it isn't empty, else the same `place` and the same `title`, else a song restored from a recovery file with the same `recovery_mark`. When only the place fits, or the recovery file has no mark, it is only listed. With the same `workspace` at another place: offered only if the song isn't at the first place any more.
- The mark is made anew for each session and each time the window shows another song. It is never taken from a file's name, because `recovery.mgj` and `recovery-<n>.mgj` are used again. A song that was restored gets a new mark; a copy offered for it takes that one over.
- Same track: `id`, `name` and `notes_sha256`. Otherwise MG-5279's rules for a track that is gone.
- `song` and `track` come from what was noted while recording, never from the document at the stop.
- A wrong check sum or a newer schema: named, not offered, not deleted by the studio. A file that can't be opened now: tried again at the next opening.
- Unfinished `.tmp` files of this folder are removed at the start, when no running studio writes them.
- At most 100,000 notes in one file; a longer recording stays in the window only and says so.
