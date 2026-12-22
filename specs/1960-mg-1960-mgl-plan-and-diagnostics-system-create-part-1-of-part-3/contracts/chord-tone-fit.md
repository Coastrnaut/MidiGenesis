# Contract: mgl.compile.chord_tone_fit

Severity note, path `/genre`. Message (one line):

`harmony.chord_tone_ratio <v> is above the upper edge <h> of the GENRE <g> band (advisory only: the band is engine-calibrated, not a quality target)`

`<v>`, `<h>`: three decimals. `<g>`: the GENRE id. At most one per compile. Never changes the song or the outcome.
Helper: `std::optional<Diagnostic> chordToneFitAlarm(const std::string& genre, double ratio)` in
`midigenesis/mgl/compiler.h` returns the note (without location) or nothing.
