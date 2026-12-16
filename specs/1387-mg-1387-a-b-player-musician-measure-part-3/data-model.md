# Data model: preview pair

| Field | Meaning |
|---|---|
| `lufsBefore` (A, B) | integrated loudness of the rendered side, none when not measurable |
| `gainDb` (A, B) | applied gain, 0 or negative; 0 for both when matching is off |
| `lufsAfter` (A, B) | loudness of the samples that are written |
| `differenceLu` | absolute difference of the two `lufsAfter`, none when a side is not measurable |
| `matched` | true when matching was asked for and reached |

Rules: at most one gain differs from 0. `matched` implies `differenceLu` at most 0.5. With matching off the samples are not touched.
