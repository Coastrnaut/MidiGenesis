# Contract: saving an unsaved song outside a song folder

**Order**: choose the file (the song's own file: no window), compare the song, write.

**Codes** inside the window:

| Code | When | Words |
|---|---|---|
| `save.song_changed` | the song shown is another one than asked about | `Not saved: the song changed while you chose the file.` |
| `save.no_file` | no file was chosen | `Not saved: no file was chosen.` |
| the store's code | the file cannot be written | the store's reason; in the ways below with `Not saved: ` before it |

**What each way adds**:

| Way | After the words | Then |
|---|---|---|
| Save | nothing | the song stays unsaved |
| Closing | `The studio stays open.` | the window stays open, the journal is kept |
| File > New | changed song: `Nothing was replaced.`; else only `Nothing changed: the song is as it was.` (MG-1672) | code `new.cancelled` |
| Another song (MG-4349) | `Nothing was opened.` | code `doc.open.not_saved` |

**Questions of closing and File > New**: an answer Save or Discard counts only when the song shown is still the one asked about; else the same question
comes again. Cancel always counts.
