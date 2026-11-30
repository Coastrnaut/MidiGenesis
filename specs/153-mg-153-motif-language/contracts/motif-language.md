# Contract: MGL motif language (MG-153), addendum to mgl-ast-v1 §9.2

## Text
```
theme item  := ... | 'INTERVALS' pitch { int | 'R' } | 'TRANSFORM' transform      (TRANSFORM repeatable)
transform   := TRANSPOSE int | INVERT pitch | RETROGRADE | AUGMENT ratio | DIMINISH ratio | FRAGMENT int '..' int
ratio       := int | N/D                       (operation names are words, any case)
statement   := ... | 'PHRASE' name '{' item { ';' item } [';'] '}'
phrase item := name { transform } | 'REST' duration
```
New keywords: INTERVALS, PHRASE, REST, TRANSFORM.

## JSON
- theme: `intervals` `{start: pitch, steps: [int | "r"] (≥1)}`, `transforms` `[{op, semitones?, axis?, factor?, from?, to?}]` (≥1 when present); `op` enum transpose|invert|retrograde|augment|diminish|fragment; `factor` rational string ("2", "3/2").
- document: `phrases` `[{name, items: [{ref, transforms?} | {rest: duration}] (≥1)}]`.

## Identity
`mot1-` + 16 lowercase hex of FNV-1a-64 over `mot1|` + items joined by `;`, item = `<midi>:<n>/<d>` or `r:<n>/<d>` (reduced
whole-note fraction). Empty motif: `mot1|`.

## Recurrences
One record per reference item (`ref`, source identity, identity after the item's transforms, offset in whole notes,
top-level item index, depth 0). For an untransformed reference to a phrase, that phrase's own records follow, with
offsets shifted and depth + 1. A transformed phrase reference contributes only its own record: after retrograde,
fragment or scaling, the inner positions would no longer be correct.

## Codes
`mgl.motif.cycle`, `mgl.motif.contradiction`, `mgl.motif.argument`, `mgl.motif.factor`, `mgl.motif.fragment_range`,
`mgl.motif.range`, `mgl.motif.duplicate_name`, `mgl.motif.too_deep`, `mgl.motif.too_long`; reused `mgl.sem.unknown_reference`,
`mgl.sem.duplicate_name`.

## API (include/midigenesis/mgl/motif.h)
`motifIdentity`, `applyTransform`, `resolveMotifs(doc, MotifOptions)`.
