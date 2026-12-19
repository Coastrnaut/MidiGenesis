# Contract: mgl.compile.genre_default

Severity note. Messages:
- `track <NAME>: ENGINE <engine> from GENRE <genre>`
- `track <NAME>: INSTRUMENT <instrument> (program <n>) from GENRE <genre>`

Order: tracks in plan order, ENGINE before INSTRUMENT. Written only when a field was filled; the
`mgl.compile.unrealized` GENRE note is written only when nothing was filled.
