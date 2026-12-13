# Contract: opening a MIDI file as a song

`openSong(bytes, path)` and `openSongFile(path)` return the song of `smfToComposition` with these changes, in this order:

| Step | Changes | Feature |
|---|---|---|
| Bass from the register | role of at most one track; its name when the file names no track so | MG-2234 |

Errors are those of `readFileBytes`, `readSmf` and `smfToComposition`.
