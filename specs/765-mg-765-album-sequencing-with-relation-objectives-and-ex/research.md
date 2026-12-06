# Research: Album sequencing (MG-765, R6-101)

## R1 Objective
- **Decision**: lexicographic (violations, seam distance, input rank).
- **Rationale**: declared relations are constraints first; seam distance ranks orders that meet the same constraints;
  input rank makes ties deterministic (clarification Q2).
- **Alternatives**: weighted sum (needs weights nobody declared).

## R2 Baseline
- **Decision**: exact enumeration up to 8 tracks (40,320 orders), 100,000 seeded samples above (clarification Q3);
  percentile 100 x (worse + equal/2) / orders as in MG-695.
- **Rationale**: Neto et al. (2023, 2025) compare observed album orders with permutations of the same tracks; the exact
  null removes sampling error where it is cheap.

## R3 Positional relations
- **Decision**: the plan's step p applies to whichever tracks occupy positions p and p+1.
- **Rationale**: MG-759 plans are positional (pairs[n-1]); sequencing searches for tracks that meet the declared flow.

## R4 Curves
- **Decision**: energy (planned), tempo, density, register per position.
- **Rationale**: Neto et al. 2025 report feature arcs along track sequences; these four are already measured in the
  product.
