# Minimalism and Phase Requirements Quality Checklist: MG-243

**Purpose**: Unit tests for the MG-243 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus distinctive transformations and bounded cycles, then generic-technique provenance, locks, offline, regression.

## Distinctive Transformations

- [x] CHK001 - Does each of the five transformations state an exact rule readable from its notes (pitches, onsets, durations, velocities)? [Clarity, Spec §US1]
- [x] CHK002 - Is it stated how the additive and phase strategies differ from the existing `additive_process` and `phasing_process`? [Consistency, research.md §Decisions]
- [x] CHK003 - Are the seeded choices (cell length, rank bands, removal order, duration parts) enumerated with their ranges? [Completeness, Spec §Clarifications Q1, Q3]
- [x] CHK004 - Is the separation of the two phase voices specified so they can be told apart and never collide? [Clarity, Spec §Clarifications Q4]

## Bounded Cycles

- [x] CHK005 - Is the cycle length of every transformation stated as a finite, computable quantity? [Measurability, Spec §Clarifications Q2]
- [x] CHK006 - Is the phase-offset formula and its period (2N bars) defined unambiguously, including drift-bar onset rounding? [Clarity, Spec §US1.3, §Edge Cases]
- [x] CHK007 - Is the permutation order (lexicographic successor, wrap to ascending) and its cycle length defined? [Clarity, Spec §US1.4, §US2.2]
- [x] CHK008 - Is the guarantee that successive permutation bars differ (at least two distinct duration values) stated? [Edge Case, Spec §Clarifications Q3]

## Errors, Locks, Offline, Provenance

- [x] CHK009 - Are all typed errors and their triggers (bars, span, short bars, budget, unknown id) listed? [Coverage, Spec §US3, §FR-008]
- [x] CHK010 - Is truncation behaviour for short spans (additive stages, subtractive cycles) specified? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is it stated that context chords are only read and no network access occurs? [Coverage, Spec §Edge Cases, §FR-010]
- [x] CHK012 - Is "generic technique, no imitation of named works, no copied patterns" stated as a requirement with its provenance? [Compliance, Spec §FR-010, research.md]

## Regression and Distinctness

- [x] CHK013 - Are comparator strategies named and "fails" defined for FR-009? [Measurability, Spec §FR-009]
- [x] CHK014 - Are catalog growth (244 -> 249), append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003]
- [x] CHK015 - Are the evaluation contexts and seed count for SC-002 specified? [Clarity, Spec §SC-002]
- [x] CHK016 - Is it documented which aspects are meaningful and which arbitrary for each transformation? [Honesty, research.md]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked exact checkable properties per strategy with named comparators, the stiff-string and beat formulas with independent reference values, finite cycle lengths for the process strategies, exact theme-return equalities per form, and the energy model (density, dynamics, register only; no harmonic tension between chord and melody) with its closed-form bound. Catalog counts in these specs were corrected at merge to 239 -> 260 (constraint-search strategies withdrawn earlier); sources renumbered S112/S113 to avoid clashing with S110/S111.
