# Contract: report lines of MG-4163

- `midigenesis validate FILE.mid`: `warning [score.overlap_across_tracks] same key C4 on channel 1 sounds in tracks 'A' and 'B' at once; the first note-off ends both (track <id>) @tick <t>`; open notes print as `note [<code>] <message>`.
- `midigenesis adherence FILE --brief B.json --findings`: findings list holds form.extra_bars located at the ringing note.
- Import notes: `import.track_split_by_channel`, `import.tempo_inside_bar`; never warnings in readers that tell notes from warnings.
- Exit codes unchanged: warnings and notes do not change them.
