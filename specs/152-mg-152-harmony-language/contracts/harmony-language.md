# Contract: MGL harmony language (MG-152), addendum to mgl-ast-v1 §9

## Text grammar
```
harmony   := 'HARMONY' [name] '{' bars { ';' item } [';'] '}'
item      := 'VOICING' voicing
           | 'CADENCE' cadence ['AT' 'BAR' int]
           | 'MODULATE' KEY_WORD 'AT' 'BAR' int        (KEY_WORD as in KEY: D_MINOR)
           | 'LOCK' ('BARS' int '..' int | 'BAR' int)
bar item  := chord-symbol | roman
roman     := [b|#] (I|II|III|IV|V|VI|VII|i|ii|iii|iv|v|vi|vii) suffix [ '/' numeral ]
```
New keywords: `CADENCE`, `LOCK`, `MODULATE`, `VOICING`. Enumerations accept upper- or lowercase words.

## JSON (optional fields of a harmony object; omitted when empty)
| Field | Type |
|---|---|
| `voicing` | enum close, open, drop2, drop3, spread |
| `cadences[]` | `{type: enum authentic/half/plagal/deceptive, bar?: int}` |
| `modulations[]` | `{key: {tonic, mode}, bar: int}` |
| `locks[]` | `{from: int, to: int}` (`LOCK BAR n` = from n to n) |

Bar items may be roman numeral strings.

## Semantics
See spec clarifications and plan Design Notes. Diagnostic codes: `mgl.harm.roman_without_key`, `mgl.harm.unknown_roman`,
`mgl.harm.bar_range`, `mgl.harm.lock_range`, `mgl.harm.duplicate_modulation`, `mgl.harm.cadence_mismatch`,
`mgl.harm.inexact_split`, `mgl.harm.locked`.

## API (include/midigenesis/mgl/harmony.h)
`expandHarmonyBars`, `checkHarmony`, `realizeHarmony(doc, timeline)`, `transposeHarmony(doc, semitones)`,
`toChordEvents(realization)`, `applyHarmony(composition, events)`.
