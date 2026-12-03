# Research: MG-632 Owner preference loop

Sources are already in the register (docs/research/sources.json; song-craft register row MG-632); no new source is
added by this feature.

## R1. Rating model

- **Decision**: reuse the MG-283 L2-regularized Bradley-Terry fit (`mg::pref::fitBradleyTerry`) unchanged.
- **Rationale**: paired comparisons are the Bradley-Terry setting (S039, Bradley and Terry 1952); MM/Newton
  estimation converges for connected designs (S1122, Hunter 2004); the ridge term keeps strengths finite when a
  variant wins every comparison, which is common in small owner sets.
- **Alternatives**: Elo-style online updates (order dependent, no standard errors); raw win counts (ignore who was
  beaten). Rejected.

## R2. Balanced presentation

- **Decision**: Euler orientation for side balance (|A-B| <= 1), seeded shuffle with no adjacent identical pair,
  repeats swapped and spaced.
- **Rationale**: blind randomized presentation with hidden references is the standard listening-test practice (S037,
  ITU-R BS.1534-3 MUSHRA); MG-284 already counterbalances positions and keeps the key sealed. Swapping sides on the
  repeat makes a pure position preference show up as inconsistency.
- **Alternatives**: greedy orientation (no guarantee); random sides (imbalance grows with n). Rejected.

## R3. Consistency rate

- **Decision**: test-retest agreement on repeated pairs (same winner, or both no preference), unknown without rated
  repeats; shown with its counts.
- **Rationale**: people mispredict their own recall and judgements (S1114); no single-listener reliability figure
  exists (register limit), so the plain agreement share with counts is reported, not a coefficient with an implied
  threshold.
- **Alternatives**: circular-triad counts (Kendall) need complete designs; Cohen's kappa needs two raters. Deferred.

## R4. Where the key lives

- **Decision**: key path supplied separately and refused when inside the listening folder (canonical path check).
- **Rationale**: the research script (docs/lab/cookbook/listening_pairs.py) wrote `key.json` next to the clips; the
  CLAUDE.md research rule requires the answer key outside the listening folder.

## R5. Synthetic versus owner listening

- **Decision**: provenance vocabulary of MG-284 (`owner-run` | `synthetic-test`) in the sheet header; synthetic maps
  to `Provenance::Synthetic` whose MG-283 data label already reads "synthetic fixture only (not a human
  preference)"; synthetic sheets are refused by the workspace import so they can never reach MG-504/MG-506.
- **Rationale**: constitution VI; acceptance of MG-632.

## R6. Workspace integration

- **Decision**: import owner-run choices as MG-504 person records; do not change MG-506.
- **Rationale**: MG-506 already weights "your choices" with 1/(1+e^-s) and labels sufficiency; one authority for the
  person's pairwise preferences (no duplicate store).
