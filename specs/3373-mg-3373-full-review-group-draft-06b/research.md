# Research: MG-3373

## R1. Layer, not a change to the statistics port
- Decision: a new verdict layer. The port must equal the research statistics script, and its p 1 for all-zero differences
  is the script's answer (experiment_stats_paired.cpp:259).
- Alternative: add a status to `studio stats paired`. That changes parity outputs and their recorded captures. Rejected.

## R2. When the threshold cannot be reached
- Decision: compare `min_attainable_p` with alpha. With the exact test, the smallest two-sided p for n changed pairs is
  2 x 2^-n: 0.5 for 2 pairs, 0.0625 for 5 and 0.03125 for 6. So at alpha 0.05, 5 or fewer changed pairs give
  `threshold_unreachable`.

## R3. Rank agreement
- Decision: reuse `mg::analysis::kendallTauB` over optional values, which already gives `too_few` and `constant`. The port's
  bare NaN stays unchanged for parity.

## R4. Direction
- Decision: the sign of the median of the changed differences (B minus A), per the clarification. A median of 0 with a
  supported test cannot happen in practice, but if it did, the direction is null and the reason `direction_unclear`.

## R5. Out of scope
- CX015-0133 transition usage and the abrupt/smooth contrast: these are metric validity questions (split MG-3373b, research
  ruling).
