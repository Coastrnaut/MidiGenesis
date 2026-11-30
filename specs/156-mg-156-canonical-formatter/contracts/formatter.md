# Contract: MGL canonical formatter and versioning (MG-156), addendum to mgl-ast-v1 §9.5

## Canonical text
```
MGL 1
COMPOSITION "<escaped title>"
PPQ <n>
PICKUP <duration>
KEY <TONIC>_<MODE upper>
TEMPO <bpm> [AT BAR <b> [BEAT <beat>]]            (one line per tempo, document order)
METER <n>/<d> [AT BAR <b>]
SECTION <name> <bars> BARS [{ TYPE <T>; ENERGY <e> [TO <e2>]; TENSION <t>; HARMONY <h> }]
HARMONY <name> { <bars> [; VOICING V; CADENCE T [AT BAR n]...; MODULATE K AT BAR n...; LOCK BAR n | LOCK BARS a..b...] }
THEME <name> [FROM <src>] { MOTIF ...; INTERVALS ...; RHYTHM ...; DEVELOPMENT D; TRANSFORM ...* }
PHRASE <name> { <item>; ... }
TRACK <name> { ENGINE e; ROLE R; FOLLOW HARMONY h | FOLLOW TRACK t; REGISTER lo..hi; THEME t; VARIATION v; PARAM k = v*;
               SECTIONS a, b; CHANNEL c; PROGRAM p; INSTRUMENT i; DENSITY d; IN S { ENGINE e; DENSITY d; PARAM k = v*; VARIATION v; MUTE }* }
PATCH TRACK <t> BAR n | BARS a..b { <op>; ... }
```
Omitted when unset; enum words uppercase; group repeat `xN` only when N ≠ 1; `R` for rests; LF endings, one trailing newline.

## API (include/midigenesis/mgl/format.h)
`formatText(doc) -> FormatResult`, `formatSource(source, OutputForm) -> FormatResult`, `detectVersion(json)`,
`migrateJson(json, registry = builtin)`, `MigrationRegistry::builtin()`.

## Codes
`mgl.fmt.unrepresentable`, `mgl.fmt.comments_dropped` (note), `mgl.migrate.bad_version`, `mgl.migrate.unsupported_version`,
`mgl.migrate.newer_version`, `mgl.migrate.unknown_format`, `mgl.migrate.no_path`, `mgl.migrate.invalid_legacy`,
`mgl.migrate.dropped_field` (note).
