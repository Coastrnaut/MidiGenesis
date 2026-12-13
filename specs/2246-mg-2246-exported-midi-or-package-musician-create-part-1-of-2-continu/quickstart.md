# Quickstart: Chord symbols, no sound changes, and production MIDI from the studio command

1. `midigenesis export song.mgproj --dir out --no-audio --chord-symbols`, then look at the `harmony` elements of `out/<name>/score.musicxml`.
2. `midigenesis midi-export song.mgproj --dir out2 --no-program-changes`, then `mg_oracle_smf --dump`: no entry of kind `program`.
3. `midigenesis_ws studio export --project P --format production --out out3`.

The tests are written and not run in this build phase.
