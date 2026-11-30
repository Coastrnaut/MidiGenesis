# Narrative Energy Requirements Quality Checklist: MG-245

**Purpose**: Unit tests for the MG-245 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus the exact energy model and target-curve comparisons, then scope boundaries, locks, offline, regression.

## Energy Model

- [x] CHK001 - Is the energy model stated exactly (components, normalisation, combination) so it can be recomputed from notes alone? [Clarity, Spec §US1.1]
- [x] CHK002 - Is the realisation of each component target and its rounding rule specified? [Completeness, Spec §US1.2]
- [x] CHK003 - Is the bound on |E - target| stated in closed form and justified per component? [Measurability, Spec §US1.2]
- [x] CHK004 - Is it stated which dimensions are excluded from the model (tonal/harmonic tension, tempo) and that harmony does not drive note choice? [Scope, Spec §Clarifications Q1, §FR-010]

## Target Curves

- [x] CHK005 - Is every curve's parameterisation (knots, levels, seeded choices) enumerated? [Completeness, Spec §US2, §Clarifications Q3]
- [x] CHK006 - Are shape claims (late single peak, rising multiple peaks, monotone release, staged density) stated as checkable properties on the sampled curve? [Measurability, Spec §US2, §Edge Cases]
- [x] CHK007 - Is the order of seeded draws specified so a target can be reproduced from the stream? [Clarity, Spec §Clarifications Q3]
- [x] CHK008 - Is the coarse sampling at bar centres for short spans acknowledged? [Edge Case, Spec §Edge Cases]

## Errors, Locks, Offline, Honesty

- [x] CHK009 - Are all typed errors and their triggers listed, with the rationale for the four-bar minimum? [Coverage, Spec §US3, §Clarifications Q5]
- [x] CHK010 - Is the near-zero density case (at least one onset per bar) specified? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is it stated that context chords are only read and no network access occurs? [Coverage, Spec §Edge Cases, §FR-010]
- [x] CHK012 - Is the energy model presented as an arrangement proxy without perceptual or emotional claims? [Honesty, Spec §Assumptions]

## Regression and Distinctness

- [x] CHK013 - Are comparator strategies named and "fails" defined for FR-009? [Measurability, Spec §FR-009]
- [x] CHK014 - Are catalog growth (255 -> 260), append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003]
- [x] CHK015 - Are the evaluation contexts and seed count for SC-002 specified? [Clarity, Spec §SC-002]
- [x] CHK016 - Is it documented which aspects are meaningful and which arbitrary for each curve? [Honesty, research.md]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked exact checkable properties per strategy with named comparators, the stiff-string and beat formulas with independent reference values, finite cycle lengths for the process strategies, exact theme-return equalities per form, and the energy model (density, dynamics, register only; no harmonic tension between chord and melody) with its closed-form bound. Catalog counts in these specs were corrected at merge to 239 -> 260 (constraint-search strategies withdrawn earlier); sources renumbered S112/S113 to avoid clashing with S110/S111.
