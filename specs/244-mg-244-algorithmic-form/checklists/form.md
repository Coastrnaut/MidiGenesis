# Algorithmic Form Requirements Quality Checklist: MG-244

**Purpose**: Unit tests for the MG-244 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus theme return and exact duration, then form distinctness, locks, offline, regression.

## Theme Return and Exact Duration

- [x] CHK001 - Is "theme return" defined per form as an exact, checkable equality (which bar equals which)? [Clarity, Spec §Clarifications Q3, §US1]
- [x] CHK002 - Is "exact duration" defined (every voice legato, covering every bar, ending on the span end) for all six forms, including the two-voice passacaglia? [Completeness, Spec §US1]
- [x] CHK003 - Are bar counts other than eight (odd K, minimum K = 5) covered by requirements? [Coverage, Spec §Edge Cases, §SC-002]

## Form Plans and Transformations

- [x] CHK004 - Is each form's plan stated for an arbitrary K, with reference strings for K = 8? [Completeness, Spec §US2.2]
- [x] CHK005 - Is every transformation defined precisely enough to compute by hand (inversion axis, ornament shape, fragment cut, division pattern)? [Clarity, Spec §US1, data-model.md]
- [x] CHK006 - Is "contrast" for rondo episodes and arch sections made measurable (band separation)? [Measurability, Spec §US1.1, §US1.3]
- [x] CHK007 - Is the simplification of the sonata-inspired plan (no modulation; +4 ranks for the second theme) stated as an assumption? [Assumption, Spec §Assumptions]
- [x] CHK008 - Is the difference between passacaglia and ground-bass development stated so they cannot satisfy each other's rule? [Consistency, research.md §Decisions]

## Errors, Locks, Offline, Provenance

- [x] CHK009 - Are all typed errors and their triggers (bars < 5, span, fewer than eight scale pitches, budget, unknown id) listed with rationale? [Coverage, Spec §US3, §Clarifications Q4]
- [x] CHK010 - Is the seeded line generation (length ranges, bands, remainder rule) specified? [Completeness, Spec §Clarifications Q2]
- [x] CHK011 - Is it stated that context chords are only read and no network access occurs? [Coverage, Spec §Edge Cases, §FR-011]
- [x] CHK012 - Is it stated that themes are original and no work is quoted, with sources limited to context? [Compliance, Spec §FR-011, research.md]

## Regression and Distinctness

- [x] CHK013 - Are comparator strategies named and "fails" defined for FR-010? [Measurability, Spec §FR-010]
- [x] CHK014 - Are catalog growth (249 -> 255), append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003]
- [x] CHK015 - Is the role assignment (Bass for the ground-bass strategy, Lead otherwise) specified? [Clarity, Spec §FR-008]
- [x] CHK016 - Is it documented which aspects are meaningful and which arbitrary for each form? [Honesty, research.md]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked exact checkable properties per strategy with named comparators, the stiff-string and beat formulas with independent reference values, finite cycle lengths for the process strategies, exact theme-return equalities per form, and the energy model (density, dynamics, register only; no harmonic tension between chord and melody) with its closed-form bound. Catalog counts in these specs were corrected at merge to 239 -> 260 (constraint-search strategies withdrawn earlier); sources renumbered S112/S113 to avoid clashing with S110/S111.
