# Research: MG-274 Multiobjective ranking

## Existing code inspected

- `analysis.h`: `WeightProfile` and `compositeScore` (round-1 weighted composite) and the MG-115 dashboard
  ranking built on it. Kept unchanged; MG-274 adds an alternative that exposes trade-offs.
- `metric_registry.h`: `MetricValue` (normalized value, unknown flag) and `findMetricSpec` for id validation.
- `calibration.h` (MG-273): calibrated bands and the two-sided fit reused for target objectives.
- `diversity.h` (MG-270): composition-level duplicate/nearest-neighbour analysis; the MG-274 archive works on the
  objective space instead (cheap, applies to any metric vectors), and the two are complementary.

## Decisions

- **Pareto dominance and fronts** (Deb et al. 2002, S111): standard definition; fronts by repeated
  non-dominated sorting (O(n^2 m) per pass is fine at the candidate counts used). Fronts expose trade-offs instead
  of collapsing them into one number (S020 Witek et al. 2014: preference for groove descriptors is not monotone,
  so no single direction is "better").
- **Common scale**: more / less / target band mapped into 0..1 where higher = closer to the stated preference.
  Target uses the MG-273 fit so calibrated bands plug in directly.
- **Unknown policy**: default `incomparable` (an unknown is not evidence either way; matches the registry rule that
  unknowns are never scored as zero); `pessimistic` is explicit and reported.
- **Crowding distance** (Deb et al. 2002): boundary members infinite, inner members sum of neighbour gaps; used
  only as a tie-breaker after front and preference score.
- **Preference score**: weighted mean of known objective values with the known-weight share reported; applied only
  within a front so weights never override dominance.
- **Diversity archive**: greedy in rank order with an RMS objective-space distance threshold; deterministic.
- **Bradley-Terry** (S039, mapped to MG-274 in the register): a paired-comparison model for human preference data.
  No human comparisons exist (human evidence is pending), so it is not used here; recorded as a limitation and
  deferred to the human-evaluation features.
- Rejected: hypervolume-based ranking (exponential in objectives, needs a reference point), epsilon-dominance
  archives (extra tuning parameter), learned preference models (no data, out of scope).

## Sources

- **S111 (new) Deb, Pratap, Agarwal, Meyarivan 2002**, "A fast and elitist multiobjective genetic algorithm:
  NSGA-II", IEEE Transactions on Evolutionary Computation 6(2):182-197, DOI 10.1109/4235.996017 (Crossref record
  verified 2026-11-30; article text not read). Claims used: non-dominated sorting into fronts and a crowding
  distance that favours less crowded solutions within a front. Limitation: bibliographic record only; definitions
  used in their standard form; NSGA-II's evolutionary loop is not used.
- **S020 Witek et al. 2014** (existing): descriptor-preference relations are not monotone (inverted U), so a
  single maximized score is unjustified.
- **S039 Bradley and Terry 1952** (existing): not used (no human paired comparisons); see decisions.
