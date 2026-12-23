# Research: MG-4195

## R1 Where to name muted parts

- Decision: a function of the song (`exporter::mutedPartLines(song, leftOut)`) whose lines both CLI commands print as
  `muted_part: ...` on standard output.
- Rationale: AC-2 keeps every written file; the song, not the written file, knows which parts are muted (the MIDI writer
  never sees the flag when the parts are left out). One function keeps the two commands' wording the same.
- Alternatives: a field in SmfExportReport (seen only for files that hold the part, so a left-out part would need a
  second path; also changes the report every caller shows); an item in export_report.json (changes a written file).

## R2 What exists today

- `--exclude-muted` exists on both commands (MG-1529 bundle, MG-1390 midi-export). The bundle lists left-out parts as
  `muted_track` items in export_report.json and counts them in `export_drop: muted_track=N`; midi-export prints
  `excluded=N` and marks `excluded: muted` in stems.json. Neither prints a part's name, and without the option nothing
  is said at all. `midigenesis lanes` (MG-3539) already ends a part line with "muted in the song"; that command is
  not changed.

## R3 Wording

- Decision: "track <n> '<name>' is muted in the song but is in the MIDI files with its <count>, so it plays there
  (--exclude-muted leaves it out)" and "track <n> '<name>' is muted in the song and is left out of the MIDI files
  (<count>)", where <count> is "1 note", "N notes" or "no notes" (a part with no notes has no ", so it plays there"); <n> is the 1-based place in the song; <name> is the
  part's name or its role name.
- Rationale: plain words, the same quoting as the other export lines (`track 2 'GTR'`).
