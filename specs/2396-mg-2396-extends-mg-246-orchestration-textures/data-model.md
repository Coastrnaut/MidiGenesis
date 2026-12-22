# Data Model: MG-2396

## BlendDeclaration
- `trackA`, `trackB`: exact track names, distinct, each naming exactly one pitched track (errors `orch.blend.track`,
  `orch.blend.pair`).
- `firstBar`, `lastBar`: optional, 1 <= first <= last (error `orch.blend.bars`).
- Input form `{"tracks":[a,b],"bars":[first,last]?}`; anything else `orch.blend.malformed`.

## Finding
- `bar` (1-based), `tracks` [a, b] in song track order, `note_ids` (sorted unique, both tracks), `status`
  `collision` | `blend`, `declaration` (0-based index; only for a blend).

## Diagnosis
- `schema` `mg.register_blend_diagnosis/1`, `collisions` (count of collision findings), `blends` (count of blend findings),
  `involved_notes` (distinct notes in collision findings), `findings`, `lines`.
