# Data model: Round 6 power recheck (RP-175)

## EntryRow
- id (E02..E63), weight (contrast | reanalysis), family (claim reason or none), m_family (int)
- n (int; primary units), test (string), alpha (0.05), sided (one | descriptive)
- effect (string), source (paper result id or "none")
- power_family, power_round (float or null), mde_family, mde_round (float or null, unit stated)
- flags (subset of: underpowered, trivial, inconsistent, support_without_test), fix (string; required when flags
  non-empty)
- Validation: every contrast and reanalysis id in the experiments-r6.md index appears exactly once.

## E63Block
- n_heldout 22, n_tuning 30, margin 0.10, sd grid, power_normal_family/round, power_bootstrap_family,
  n_heldout_needed, margin_needed

## HolmSummary
- m_round 18, alpha_round_first 0.05/18, pass_prob per entry with basis, expected passes, simulated distribution
