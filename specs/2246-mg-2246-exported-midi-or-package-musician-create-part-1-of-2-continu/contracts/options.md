# Contract: three export options

1. `midigenesis export SONG --dir DIR --chord-symbols` and `studio export --format musicxml|package --chord-symbols`: `score.musicxml` holds one `harmony` element per chord.
   With another format: `studio.usage.chord_symbols`, exit 2.
2. `midigenesis midi-export ... --no-program-changes`, the guided export's check box "No program changes", and `studio export --format production --no-program-changes`:
   no program change and no bank select (controllers 0 and 32) in any MIDI file. `stems.json` `options.program_changes` is `false`; the checklist says that sounds are chosen
   in the DAW.
3. `studio export --format production --out DIR [--articulations none|keyswitch-basic|cc-basic] [--exclude-muted] [--no-program-changes]`: writes `DIR/song/` as
   `midi-export --name song` does, and `song.production.manifest.json`. An existing `DIR/song` is refused with `studio.output.exists`, also with `--overwrite`. These three
   options with another format: `studio.usage.production_option`, exit 2.

Without these options every file is as before.
