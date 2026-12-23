# Contract: the file of the song shown

1. Save writes `path()` without asking only while the song that was opened from it, or saved to it, is shown.
2. `loadSong` that answers ok outside a song folder leaves `path()` empty before `changed` is sent. When it is refused, `path()` stays.
3. `undo()` and `redo()` that reach another song leave `path()` empty before `changed` is sent.
4. No code, message or question is added. Save without a file answers as MG-4434 says (`save.no_file`, `save.song_changed`).
