# Contract: licence mark and export notices (MG-2120)

## studio export
`--licence TEXT` with `--format mid | musicxml | package`; other formats: `studio.usage.licence`, exit 2, nothing written.
Result JSON gains `licence` (the text) when given, and `notices: [{code, text}]` for `mid` and `production`.

## midigenesis midi-export
Before its `midi-export ...` summary line (which stays last), prints `notice: midi_no_timbre: <text>` and `notice: polymeter: <text>` on stdout.
`daw_import_checklist.md` gains a `## Known limits` section with one bullet per notice.

## Files
- SMF: FF 02 copyright = licence at tick 0 on the conductor track (before the FF 01 AI mark).
- MusicXML: `<rights>` = licence inside `<identification>`.
- Import: `metadata.licence`.

## Notice texts
- `midi_no_timbre`: "MIDI holds notes and controllers but no sound: how this song sounds depends on the synth or
  instrument you choose in your player or DAW."
- `polymeter`: "One meter applies to all tracks at a time: MGL and the MIDI export cannot write tracks in different meters
  at once (polymeter)."
