# Contract: muted part lines of `export` and `midi-export`

Printed on standard output, one per muted part in the song's track order; none when no part is muted; not printed by
`midi-export --preview` or by a refused export.

Without `--exclude-muted`:

    muted_part: track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there (--exclude-muted leaves it out)
    muted_part: track 4 'Sketch' is muted in the song but is in the MIDI files with no notes (--exclude-muted leaves it out)

With `--exclude-muted`:

    muted_part: track 2 'Pad' is muted in the song and is left out of the MIDI files (1 note)
    muted_part: track 4 'Sketch' is muted in the song and is left out of the MIDI files (no notes)

`export SONG --out OUT.mid` (always writes muted parts, refuses `--exclude-muted`): the first form without
" (--exclude-muted leaves it out)", after the report lines and before the `wrote` line:

    muted_part: track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there
    muted_part: track 4 'Sketch' is muted in the song but is in the MIDI files with no notes

`export`: after the `register_check:` line. `midi-export`: after the `notice:` lines, before the `midi-export ...` summary
line. Written files: unchanged.
