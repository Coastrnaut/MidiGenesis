# Expression Requirements Quality Checklist: MG-248

**Purpose**: Unit tests for the MG-248 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus note lifecycle, global duration and the exact expression rules, then scope boundaries, locks, offline, regression.

## Lifecycle and Global Duration

- [x] CHK001 - Are "note lifecycle preserved" and "global duration preserved" defined as checkable equalities? [Clarity, Spec §User Scenarios]
- [x] CHK002 - Is the base line specified well enough (draw order, durations, pitch walk, velocity) to be reproduced independently? [Completeness, Spec §Clarifications Q1]
- [x] CHK003 - Is it stated how durations are recomputed after onsets move and that bar lines remain fixed points? [Clarity, Spec §Clarifications Q3, §US2]

## Expression Rules

- [x] CHK004 - Are the crescendo phrase boundaries and velocity formula specified exactly, including a shorter last phrase? [Completeness, Spec §US1.1]
- [x] CHK005 - Are metric weights defined for every meter in scope and are melodic peaks defined at the line ends? [Coverage, Spec §US1.2, §Clarifications Q2]
- [x] CHK006 - Are the ritardando cadence bars and map stated exactly, and is the claim "gaps grow" justified by the map's slope? [Measurability, Spec §US2.1]
- [x] CHK007 - Are the rubato values, map and compensation (bar line kept) specified exactly? [Clarity, Spec §US2.2]
- [x] CHK008 - Are the ensemble second voice, deviation size, sign draws and the moved/unmoved onsets specified? [Completeness, Spec §US2.3, §Clarifications Q4]
- [x] CHK009 - Are legato/staccato alternation, the last-bar rule and staccato duration rounding specified? [Clarity, Spec §US3.1]

## Errors, Locks, Offline, Honesty

- [x] CHK010 - Are all typed errors and their triggers listed? [Coverage, Spec §US4]
- [x] CHK011 - Is it stated that context chords are only read and no network access occurs? [Coverage, Spec §Edge Cases, §FR-011]
- [x] CHK012 - Are the rules presented without perceptual or "human-like" claims and without imitation of performers? [Honesty, Spec §Assumptions]

## Regression and Distinctness

- [x] CHK013 - Are comparator strategies named and is the comparison base (comparator's own stream) defined for FR-010? [Measurability, Spec §FR-010, §Clarifications Q5]
- [x] CHK014 - Are catalog growth, append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003]
- [x] CHK015 - Are the evaluation contexts and seed count for SC-001 specified? [Clarity, Spec §SC-001]
- [x] CHK016 - Is it documented which aspects are meaningful and which arbitrary for each rule? [Honesty, research.md]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked exact per-strategy properties over 5 seeds x 5 contexts with named comparators, expression strategies that keep pitches, order, note count and bar lines of the base line, transition windows with no note crossing the window start, and instrument ranges stated as general-practice defaults without playability claims beyond the constraints. Catalog counts were corrected at merge to 268 -> 292.
