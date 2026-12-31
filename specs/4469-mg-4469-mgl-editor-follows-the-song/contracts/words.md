# Contract: what the MGL editor shows

| Event | Editor | Stored plan text |
|---|---|---|
| Song folder opened by any door, branch changed | the text stored for the new place; empty without one | unchanged on both places |
| Anything else in the song changes, a background save | unchanged, caret and undo steps too | as typed |
| The person types, formats, applies a fix, uses the offered text | as typed | marked for the next save |
| Branch change refused | unchanged | unchanged |

## Text without a place

Below the state line, only while there is one for this place:

- Line (`mglAside`): `Not in this song: "<first 60 characters>". This plan text was typed where it could not be saved, or another text took its place. It is kept until this window is closed.`
- Button (`mglAsideUse`): `Use that text here`; for a screen reader also: `Makes it the plan text of this branch; the text shown now is offered in its place`.

Several texts of one place are offered one after the other. A text equal to the one shown isn't offered. Line breaks in the first 60 characters are shown as spaces. The line is plain text.
