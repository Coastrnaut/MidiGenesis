# Research: Per-metric explanations (MG-3623)

All decisions were taken when the feature was built (56aaa3513, ef3a590f7); recorded here for traceability.

## D1 Points as the unit of movement
- Decision: a term's movement is 100 x (after contribution - before contribution), where contribution = weight share x value.
- Rationale: points add up exactly to the headline delta, so a reader can see which terms made the change.
- Alternatives: raw value deltas (do not sum to the score; rejected), percentage change (undefined at 0; rejected).

## D2 Lost known term refuses regardless of coverage
- Decision: a term in the parent's known set and not in the child's refuses the comparison.
- Rationale: F16 acceptance ("reject a lost known term even when the aggregate coverage is unchanged", the 147 lost-leap case); weight-0 terms can vanish without moving coverage.
- Alternatives: refuse only on a coverage drop (misses weight-0 terms; rejected).

## D3 Tie floor 1e-9
- Decision: same floor as the strict comparisons of F15 (MG-3622).
- Alternatives: display rounding (hides distinctions; rejected by F15).

## D4 Shared terms are one source
- Decision: list terms present in both scores and mark `independent_votes: false`.
- Rationale: F16 acceptance ("a single underlying measurement affecting both scores counts as one source of evidence").

## D5 Velocity percentile units
- Decision: one unit = 1/127 of the velocity span; CHART points per unit = 100 x w / (W x 127); reconcile within 1e-9.
- Rationale: reconciles the four private gains against the velocity percentile term (funk contract: +0.06056935 per unit).

## D6 Melody source naming in the product report
- Decision: `suggest --json` names the pinned lead (weighted melody.* terms) and the whole-song melody source with its fallback kind.
- Rationale: another track placed on top can change the fallback source and make melody-line metrics unknown; the reader must see which track was read.

## D7 Separate C++ unit
- Decision (ef3a590f7): move the fields into `suggest_explain.cpp`, leaving one call line in `suggest.cpp`.
- Rationale: keeps `suggest.cpp` readable and the explanation fields reviewable alone.
