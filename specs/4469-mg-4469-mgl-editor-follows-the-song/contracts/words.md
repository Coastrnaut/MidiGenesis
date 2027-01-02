# Contract: what the MGL editor shows

| Event | Editor | Stored plan text |
|---|---|---|
| Branch changed | the text stored for the new branch; empty without one (read-only with a typed text: unchanged) | unchanged on both places |
| Song folder with a plan text opened by any door | the stored text; a text typed before is offered below | unchanged |
| Song folder without a plan text opened | unchanged | as before; the next letter or branch change stores the text |
| Anything else in the song changes, a background save | unchanged, caret and undo steps too | as typed |
| The person types, formats, applies a fix, uses the offered text | as typed | marked for the next save |
| Branch change refused | unchanged | unchanged |

## Text without a place

Below the state line, only while there is one:

- Line (`mglAside`): `Not in this song: "<first 60 characters>". This plan text was typed before the song was opened, or another text took its place. It is kept until this window is closed.`
- Button (`mglAsideUse`): `Use that text here`; for a screen reader also: `Makes it the plan text of this branch; the text shown now is offered in its place`.

There is one such text at most: a window keeps its first song folder (another one is refused with `doc.ws.attached`), so only one opening can put a text aside. A text that waits already is not replaced by showing another song's text; only the button swaps it. A text equal to the one shown isn't offered. Line breaks in the first 60 characters are shown as spaces. The line is plain text.
