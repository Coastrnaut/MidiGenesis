# Contract: `midigenesis midi-export ... --exclude-muted`

Input: as before. Output folder:

- `<name>.mid`: conductor track plus every track that is not muted, in project order, with the project's end.
- `stems/`, `clips/`: no file for a muted track.
- `stems.json`: every track is listed; a muted one has `file: null`, `excluded: "muted"`. `song.tracks`, `song.sha256` and
  `song.bytes` describe the written file. `options.exclude_muted` is true.
- `daw_import_checklist.md`: the expected number of tracks is the number in the file; a line says that tracks marked
  `excluded: muted` are not in the song file; no lane box is printed for such a track.

Refusal: no unmuted track has notes or controls: `production.empty`, exit 5, nothing written.

Without the option: every byte of song, stems, clips and `stems.json` as before.
