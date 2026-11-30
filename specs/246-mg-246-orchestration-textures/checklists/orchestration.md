# Orchestration Textures Requirements Quality Checklist: MG-246

**Purpose**: Unit tests for the MG-246 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus the exact range, density and role rules per strategy, then scope boundaries, locks, offline, regression.

## Range and Role Rules

- [x] CHK001 - Is the band arithmetic (ranks, band boundaries for P and B) stated exactly so a role can be recomputed from pitches alone? [Clarity, Spec §User Scenarios]
- [x] CHK002 - Is each layer's band, onset grid, duration and velocity specified for register partition and sparse-to-dense? [Completeness, Spec §US1]
- [x] CHK003 - Are the doubling interval, shared onset/duration and velocities of octave doubling stated as exact equalities? [Measurability, Spec §US2.1]
- [x] CHK004 - Are the two handoff colours and the shared handoff note defined so that every bar's colour is checkable? [Clarity, Spec §US2.2]
- [x] CHK005 - Is the antiphonal segment length, choir assignment and per-beat note count specified? [Completeness, Spec §US2.3]
- [x] CHK006 - Is "foreground" quantified (pitch margin, velocity gap, coverage of the span)? [Measurability, Spec §US3]

## Density

- [x] CHK007 - Are per-bar note counts per layer derivable from the requirements for every meter in scope? [Measurability, Spec §US1]
- [x] CHK008 - Is the growth of sounding layers per section in sparse-to-dense specified as a checkable count? [Clarity, Spec §US1.2]

## Errors, Locks, Offline, Honesty

- [x] CHK009 - Are all typed errors and their triggers listed, including strategy-specific ones (sparse bars, octave pair)? [Coverage, Spec §US4]
- [x] CHK010 - Are fallbacks (no chord tone in a band, no harmony) specified as non-error behaviour? [Edge Case, Spec §Edge Cases, §Clarifications]
- [x] CHK011 - Is it stated that context chords are only read and no network access occurs? [Coverage, Spec §FR-011]
- [x] CHK012 - Are roles presented as declared encodings without perceptual or balance claims, and is imitation of named works excluded? [Honesty, Spec §Assumptions]

## Regression and Distinctness

- [x] CHK013 - Are comparator strategies named and "fails" defined for FR-010? [Measurability, Spec §FR-010]
- [x] CHK014 - Are catalog growth, append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003]
- [x] CHK015 - Are the evaluation contexts and seed count for SC-001 specified? [Clarity, Spec §SC-001]
- [x] CHK016 - Is it documented which aspects are meaningful and which arbitrary for each texture? [Honesty, research.md]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked exact per-strategy properties over 5 seeds x 5 contexts with named comparators, expression strategies that keep pitches, order, note count and bar lines of the base line, transition windows with no note crossing the window start, and instrument ranges stated as general-practice defaults without playability claims beyond the constraints. Catalog counts were corrected at merge to 268 -> 292.
