# Research: Near-duplicate representations (MG-743, R6-219)

## R1 Resemblance and containment
- Decision: exact set resemblance |A∩B|/|A∪B| and containment |A∩B|/|A| (both directions).
- Rationale: Broder 1997 (doi:10.1109/SEQUEN.1997.666900) defines both; containment measures a document (section)
  inside a larger one, which resemblance cannot. Songs and albums are small, so exact sets are cheap (clarification Q2).
- Alternatives: min-hash sketches (rejected: estimation error, no need at this scale).

## R2 Which symbols
- Decision: `interval` = clamped pitch interval + MG-270 IOI-ratio class; `contour` = direction of each step;
  `onset` = pitch-free onset offsets in a 2-bar window.
- Rationale: Janssen, van Kranenburg and Volk 2015 (doi:10.5281/zenodo.1418357) compare pitch-interval, contour and
  rhythm-based representations for folk-song variant detection: each is robust to a different kind of variation, which
  is exactly the invariance table needed here (transposition, re-rhythm, re-voicing, augmentation).
- Alternatives: absolute pitch n-grams (not transposition-invariant), duration ratios as in MG-085 (durations change
  with articulation; IOIs are the rhythm).

## R3 Defaults
- Decision: n = 6 for interval and contour, 2-bar onset shingles (clarification Q3; frozen before E32).
- Rationale: n = 6 equals the existing near-literal screen (MG-085), so a consumer switching to the library keeps the
  window length.

## R4 Lines
- Decision: MG-687 `voiceLines()` per pitched track; `top` mode = `top1` only.
- Rationale: one extraction for every detector (R6-019); the top mode reproduces the skyline of the old screens, so the
  re-voicing contrast is measured with the same code.

## R5 Section level
- Decision: a half-open tick span selects notes by onset before lines are built.
- Rationale: a transplanted section is compared as its own passage; onset shingles are cut at the span end on both
  sides alike.
