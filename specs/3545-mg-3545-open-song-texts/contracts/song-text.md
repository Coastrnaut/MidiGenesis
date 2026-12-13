# Contract: song text reader

`include/midigenesis/composer/song_text.h`, namespace `mg::songtext`

- `read(text, limits)` → `SongText {song, notes}` or an error. `notes`: `line` (0 = whole text), `leftOut` (true: something was not read), `what`, `text`.
- `readFile(path)` the same from a file; `loadScore(path)` only the song.
- `isSongTextPath(path)`: the name ends in `.txt`, any letter case.
- Errors: `songtext.too_large`, `songtext.too_many_lines`, `songtext.too_long` (bars or events), `songtext.not_a_song` (no statement of the format was read), `songtext.no_notes`.

Workspace: source format `songtext`; every left-out line is a dropped item `line N`, every remark a warning.

Studio: File > Open... and File > Import MIDI... accept `.txt`. Left-out lines are listed in the message box `songTextReport`; remarks are counted in the status bar and listed in its tool tip. Refusals: `import.not_midi` (neither a MIDI file nor a song text), `import.empty`.
