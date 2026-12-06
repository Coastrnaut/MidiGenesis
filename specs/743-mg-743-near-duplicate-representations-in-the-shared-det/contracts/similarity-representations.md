# Contract: similarity representations (MG-743, R6-219), version `mg-743/1`

Library: `include/midigenesis/analysis/similarity_representations.h` (mg_core, Qt-free). Consumers (MG-695, MG-703,
MG-746, selection distance) call these functions and keep no n-gram code of their own. A change of a symbol rule,
default or the JSON fields bumps the version (`mg-743/2`).

## Functions
- `representation(composition, representation, n, selection) -> Result<ReprSet>`; n = 0 means the default (6 steps,
  2 bars). Errors: `simrepr.bad_n`, `simrepr.bad_track`, `simrepr.bad_span`.
- `compareRepresentations(a, b) -> Result<ReprComparison>`. Error: `simrepr.mismatch`.
- `reprSetJson(set)`, `reprComparisonJson(comparison)`: canonical mg::Json (sorted keys).

## Symbols
| Representation | Window | Symbol | Invariant to | Sensitive to |
|---|---|---|---|---|
| interval | n steps (n + 2 notes) of a voice line | (interval clamped -12..12, round(2 log2(IOI_k/IOI_(k-1))) clamped -6..6) | transposition, tempo/augmentation, re-voicing (all voices) | re-rhythm |
| contour | n steps (n + 1 notes) of a voice line | sign of the interval | transposition, re-rhythm, augmentation, re-voicing | contour changes |
| onset | onsets in [t, t + w bars) from each onset t of a track | offsets scaled to 480 per quarter | transposition, re-voicing | re-rhythm, augmentation |

## JSON
`reprSetJson`: `{"n","representation","size","unit","version","voices","windows"}`.
`reprComparisonJson`: `{"containment_a_in_b","containment_b_in_a","known","n","representation","resemblance","shared","size_a","size_b","unit","version"}`; the three ratios are absent when `known` is false.

## Invariance table checked by core.r6_simrepr_invariance (R6-018 plantings)
| Transform | interval | contour | onset |
|---|---|---|---|
| transpose (L1-L4) | 1.0 | 1.0 | 1.0 |
| re_rhythm (L4) | < 1.0 | 1.0 | < 1.0 |
| inner_voice (L1-L4) | 1.0 | 1.0 | 1.0; and the all-voices interval containment of the source in the host window = 1.0 (top-voice containment reported, not asserted) |
| augment (L1-L4) | 1.0 | 1.0 | < 1.0 |
