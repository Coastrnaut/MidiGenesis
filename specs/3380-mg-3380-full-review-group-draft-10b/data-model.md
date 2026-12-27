# Data model: MG-3380 (additions to MG-3375's output, only with `--segments`)

## Segment additions (only when `chord_tone` is false)

| Field | Rule |
|------|------|
| `class` | `suspension` \| `passing` \| `neighbour` \| `appoggiatura` \| `unexplained`; the key is absent on chord tones and on uncovered segments |
| `reason` | fixed text per class (plan Design) |
| `resolves_to` | {pitch, start} for suspension and appoggiatura; absent otherwise |
| `flag` | `advisory` for the four named classes, `flagged` for `unexplained` |

## Track additions

| Field | Rule |
|------|------|
| `non_chord` | counts of parts by class (all five keys, zeros included); null when no part of the track is under a chord |
| `flagged` | = `non_chord.unexplained`; null with it |
