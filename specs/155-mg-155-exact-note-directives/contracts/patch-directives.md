# Contract: MGL exact note directives (MG-155), addendum to mgl-ast-v1 §9.4

## Text
```
patch := 'PATCH' 'TRACK' name ('BARS' int '..' int | 'BAR' int) '{' op { ';' op } [';'] '}'
op    := 'CLEAR' [NOTES | CONTROLS | ALL]
       | 'NOTE' pitch 'AT' position 'LENGTH' duration ['VELOCITY' int] ['ARTICULATION' word]
       | 'VELOCITY' int | 'ARTICULATION' word
       | 'CC' int '=' int 'AT' position | 'BEND' int 'AT' position
position := 'BAR' int ['BEAT' beat]
```
New keywords: ARTICULATION, BEND, CC, CLEAR, LENGTH, NOTE, PATCH, VELOCITY.

## JSON
`patches` [{`track`, `from`, `to`, `ops` [{`op`, `target`?, `pitch`?, `at`? {bar, beat?}, `length`?, `velocity`?, `articulation`?, `controller`?, `value`?}]}]

## Codes
Static: `mgl.patch.region`, `mgl.patch.argument`, `mgl.sem.range`. Apply: `mgl.patch.unknown_track`, `mgl.patch.timeline_mismatch`,
`mgl.patch.outside_region`, `mgl.patch.locked_track`, `mgl.patch.locked_note`, `mgl.patch.locked_section`, `mgl.patch.locked_chord`,
`mgl.patch.overlap` (same-pitch overlap, invalid in MIDI), `mgl.patch.boundary_note` (warning), `mgl.time.*`.

## API (include/midigenesis/mgl/patch.h)
`checkPatches(doc)`, `applyPatches(composition, doc, timeline)` (transactional), `articulationFromName`.
