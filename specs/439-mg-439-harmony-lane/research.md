# Research: MG-439 Harmony lane

## R1 Chord symbols are positioned in measures (S572)

- **Decision**: The lane shows every chord by bar and beat, with its symbol, its Roman numeral (when known) and its
  bass.
- **Rationale**: In MusicXML 4.0 (S572), a `<harmony>` element is placed in a measure, independent of any note. It carries
  either a root or a scale-degree numeral, plus a kind and an optional bass and inversion. Explicit, implied and
  alternate analyses are distinguished. Harmony is therefore a bar-positioned annotation layer, separate from the notes.
  This matches our separate `chords` list.
- **Alternatives**: Deriving chords from notes for display. Rejected: it would be a second authority, and analysis is a
  separate feature.

## R2 Stale references

- **Decision**: An index plus an identity tuple plus the song fingerprint.
- **Alternatives**: A stable chord ID. Deferred: it needs a schema change, and the identity tuple with the fingerprint is
  already never wrong.

## R3 Locks and regeneration region

- **Decision**: Reuse MG-111 `edit::setChordSymbol`, which refuses locked chords, clears the Roman numeral and returns the
  authorized region. For span edits, the region is the union of the old and new bar spans.
