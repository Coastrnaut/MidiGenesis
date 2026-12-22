# Contract: harmony withheld and local markers (MG-1306)

- Rule: bar withheld when a private harmony track (or private region on one) sounds there and no shared harmony track
  does. Harmony roles: pad, piano, chords, strings.
- Context: chord entries only in withheld bars are left out; `withheld.harmony` added; nothing else changes.
- Never in the context of a withheld bar: chord symbols, numerals, pitch classes, a progression or a key-derived chord.
- Preview row: `harmony: Harmony of bars <a>-<b> is not shared: the harmony track is private. Do not assume chords for these bars. (<N>)`.
- `localExclusionMarkers` output is for the local preview only and is never passed to a request builder.
