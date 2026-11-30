# Transition Requirements Quality Checklist: MG-249

**Purpose**: Unit tests for the MG-249 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus the exact transition window and each window rule, then scope boundaries, locks, offline, regression.

## Window and Boundary

- [x] CHK001 - Is "respecting the exact window" defined as checkable conditions (no note crossing ws, body rule, window rule, last note at the boundary)? [Clarity, Spec §User Scenarios]
- [x] CHK002 - Are the `window_bars` range, default, integer requirement and the minimum body length specified? [Completeness, Spec §FR-009, §Clarifications Q5]
- [x] CHK003 - Is the body rule (and its exceptions for the drum fill and dropout) specified well enough to be checked from notes? [Completeness, Spec §User Scenarios, §US2.3, §US3]

## Window Rules

- [x] CHK004 - Are the pivot triad candidates, the chord before the window and the arrival chord defined, including the no-harmony case? [Clarity, Spec §US1.1, §Edge Cases]
- [x] CHK005 - Are pickup length, rest, rhythm and contour preservation and the approach to the arrival root specified exactly? [Completeness, Spec §US1.2, §Clarifications Q3]
- [x] CHK006 - Are the sweep note count, direction, end rank and durations specified? [Clarity, Spec §US1.3]
- [x] CHK007 - Are the thinning gap sequence and its truncation specified? [Clarity, Spec §US2.1]
- [x] CHK008 - Are the ramp grid, velocity formula and pitch direction specified? [Measurability, Spec §US2.2]
- [x] CHK009 - Are dropout layers, their bands and what remains in the window specified? [Completeness, Spec §US2.3]
- [x] CHK010 - Are drum keys, strong beats, fill slots, tom order and velocity formula specified? [Completeness, Spec §US3.1, §Clarifications Q4]

## Errors, Locks, Offline, Honesty

- [x] CHK011 - Are all typed errors and their triggers listed (window parameter, span, meter, pivot, pickup, budget, unknown id)? [Coverage, Spec §US4]
- [x] CHK012 - Is it stated that context chords are only read, no network access occurs and no fills or patterns are copied? [Coverage, Spec §Edge Cases, §FR-012]

## Regression and Distinctness

- [x] CHK013 - Are comparator strategies named and "fails" defined for FR-011? [Measurability, Spec §FR-011]
- [x] CHK014 - Are catalog growth, append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003]
- [x] CHK015 - Are the evaluation contexts, window sizes and seed count for SC-001 specified? [Clarity, Spec §SC-001]
- [x] CHK016 - Is it documented which aspects are meaningful and which arbitrary for each device? [Honesty, research.md]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked exact per-strategy properties over 5 seeds x 5 contexts with named comparators, expression strategies that keep pitches, order, note count and bar lines of the base line, transition windows with no note crossing the window start, and instrument ranges stated as general-practice defaults without playability claims beyond the constraints. Catalog counts were corrected at merge to 268 -> 292.
