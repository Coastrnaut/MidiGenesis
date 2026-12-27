# Contract: override THEME transforms (MGL) and candidate score basis

## MGL text
```text
TRACK LEAD { THEME MAIN  IN CHORUS { THEME MAIN TRANSPOSE 5 } }
```
Grammar: `IN <section> { THEME <name> {<transform>} ... }`, where `<transform>` is the phrase-item transform form.

## MGL JSON
`tracks[i].overrides[k] = {"section": "CHORUS", "theme": "MAIN", "theme_transforms": [{"op": "transpose", "semitones": 5}]}`
(object shapes exactly as `phrases[*].items[*].transforms[*]`).

## Melody candidate
Field `scoreBasis` = "model estimate, not listening" on every candidate of every kind.
