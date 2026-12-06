# Research: Album checks (MG-695, R6-056)

## R1 Baseline for an order
- Decision: compare the observed order's score with every permutation (n <= 8) or 10,000 seeded shuffles; mid-rank percentile.
- Rationale: a permutation (shuffle) null is the standard way to ask whether an observed arrangement is better than chance; exhaustive enumeration removes Monte Carlo error where feasible (8! = 40,320).
- Alternatives: report only pass/fail of one template (rejected: no baseline, the RP-168 finding).

## R2 Profiles
- Decision: catalogue of `classic-v1` (unchanged MG-629 rules), `rise-v1`, `arch-v1`; no default.
- Rationale: clarification Q1; experiments must name the profile before running (MG-702 freezes the catalogue).

## R3 Palette and signature
- Decision: exact General MIDI program membership; contiguous roman-numeral subsequence on the realised chord map.
- Rationale: these are the declared forms in the bible (MG-629); a check must use the same terms as the declaration.

## R4 Duplication
- Decision: MG-743 `interval` resemblance (transposition- and tempo-invariant), threshold 0.5 provisional.
- Rationale: one detector library (MG-743, R6-019 lines); a transposed copy reaches 1.0.
