# Contract: MGL arrangement language (MG-154), addendum to mgl-ast-v1 §9.3

## Text
```
track item    := ... | 'INSTRUMENT' name | 'DENSITY' number | 'IN' SECTION '{' override-item { ';' override-item } '}'
override-item := 'ENGINE' id | 'DENSITY' number | 'PARAM' id '=' number | 'VARIATION' number | 'MUTE'
section item  := ... | 'ENERGY' number [ 'TO' number ]
```
New keywords: DENSITY, IN, INSTRUMENT, MUTE, TO.

## JSON
- track: `instrument` string (catalog name), `density` number, `overrides` [{`section`, `engine`?, `density`?, `params`?, `variation`?, `mute`? (true)}] (≥1 when present)
- section: `energy_to` number

## Compile output
See data-model.md. Codes: `mgl.arr.unknown_instrument`, `mgl.arr.instrument_role` (warning), `mgl.arr.inactive_section`,
`mgl.arr.duplicate_override`, `mgl.arr.energy_to_without_energy`, `mgl.arr.too_many_tracks`, `mgl.arr.channel_conflict` (warning).

## API (include/midigenesis/mgl/arrangement.h)
`checkArrangement(doc, registry)`, `assignChannels(doc)`, `compileArrangement(doc, timeline)`, `arrangementSkeleton(arrangement, doc, timeline)`.
