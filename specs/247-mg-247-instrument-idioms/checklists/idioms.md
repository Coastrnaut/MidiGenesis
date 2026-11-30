# Instrument Idioms Requirements Quality Checklist: MG-247

**Purpose**: Unit tests for the MG-247 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus the practical constraints and their exceptions per idiom, then scope boundaries, locks, offline, regression.

## Practical Constraints

- [x] CHK001 - Are the instrument ranges and the guitar tuning stated with exact values and labelled as general-practice defaults? [Clarity, Spec §User Scenarios, §Assumptions]
- [x] CHK002 - Are hand span, notes per hand, hand order and hand identification specified exactly for the piano idiom? [Completeness, Spec §US1.1]
- [x] CHK003 - Are divisi part counts, where they may change, spacing limits and the top-part floor specified? [Completeness, Spec §US1.2]
- [x] CHK004 - Is the guitar fingering condition (strings, order, fret range, fret window, open strings) defined so it can be decided from pitches alone? [Measurability, Spec §US2.1]
- [x] CHK005 - Are phrase length, rest length, leap limit and phrase-final velocity specified for wind breathing? [Clarity, Spec §US3.1]
- [x] CHK006 - Are call/response alternation, rhythm identity, register separation and the bar-end breath specified for brass? [Completeness, Spec §US3.2]

## Exceptions

- [x] CHK007 - Is every exception (piano inversion bass, divisi scale-pitch fallback, guitar open strings, wind final phrase, brass final call without response) stated with its trigger? [Coverage, Spec §US1-US3, §Clarifications]
- [x] CHK008 - Is it specified which impossible inputs fail with which typed error, as opposed to falling back? [Clarity, Spec §US4]
- [x] CHK009 - Is the intersection of the requested register with an instrument range, and its minimum span, defined? [Edge Case, Spec §Edge Cases]

## Locks, Offline, Honesty

- [x] CHK010 - Is it stated that context chords are only read and no network access occurs? [Coverage, Spec §FR-010]
- [x] CHK011 - Are playability claims limited to the stated constraints, without ergonomic or perceptual claims? [Honesty, Spec §Assumptions]
- [x] CHK012 - Are the bounds on computation (steps, guitar candidates) stated? [Non-Functional, Spec §FR-007]

## Regression and Distinctness

- [x] CHK013 - Are comparator strategies named and "fails" defined for FR-009? [Measurability, Spec §FR-009]
- [x] CHK014 - Are catalog growth, append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003]
- [x] CHK015 - Are the evaluation contexts and seed count for SC-001 specified? [Clarity, Spec §SC-001]
- [x] CHK016 - Is it documented which aspects are meaningful and which arbitrary for each idiom? [Honesty, research.md]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked exact per-strategy properties over 5 seeds x 5 contexts with named comparators, expression strategies that keep pitches, order, note count and bar lines of the base line, transition windows with no note crossing the window start, and instrument ranges stated as general-practice defaults without playability claims beyond the constraints. Catalog counts were corrected at merge to 268 -> 292.
