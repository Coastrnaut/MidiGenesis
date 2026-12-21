# Data model

## SectionFillRequest
- `section`: index into the song's sections (0-based).
- `track`: stable id of the drum part.
- `seed`: variation number, 1..9999 in the window.

## SectionFillPreview
- `request`, `baseFingerprint` (of the song it was made for), `result` (the whole resulting song).
- `bar` (1-based), `section` and `part` (names), `added`, `removed`, `keptLocked`.
- `label()`: the undo step name, "Drum fill before <section> (bar <n>)".
- `text()`: the lines shown to the person.

## Validation order
1. section exists, else `fill.section`
2. a bar lies before it, else `fill.no_bar_before`
3. the song has a drum part, else `fill.no_drum_part`; the track is one, else `fill.not_drums`
4. part, section and region locks, else `regen.locked`
5. the engine changed something, else `fill.unchanged`

## State in the panel
none -> (Preview) previewed -> (Keep) none + one undo step | (Discard) none | (any input or song change) none
