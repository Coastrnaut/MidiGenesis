# Spectral and Acoustic Mappings Requirements Quality Checklist: MG-242

**Purpose**: Unit tests for the MG-242 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus controlled pitch quantization and exact physics, then locks, offline, licence, regression.

## Controlled Pitch Quantization

- [x] CHK001 - Is the quantization rule (reference frequency, rounding direction for exact halves, error unit) stated exactly enough to recompute by hand? [Clarity, Spec §Clarifications Q1]
- [x] CHK002 - Is the admissibility tolerance (30 cents) stated as a requirement and distinguished from the 50-cent bound of plain rounding? [Measurability, Spec §FR-010]
- [x] CHK003 - Is the treatment of two partials that quantize to the same note specified? [Edge Case, Spec §Edge Cases]
- [x] CHK004 - Is it specified how the modal contour quantizes a real displacement (round-half-away-from-zero, scale positions)? [Clarity, Spec §Clarifications Q1]

## Physics and Reference Computations

- [x] CHK005 - Are all formulas (note frequency, stiff-string partial, mode shape, beat frequency) stated with their variables and units? [Completeness, Spec §US1, data-model.md]
- [x] CHK006 - Are independent reference values (440 Hz, 261.6256 Hz, 1901.955 cents, B = 0 identity) listed as acceptance? [Measurability, Spec §US1]
- [x] CHK007 - Is the idealisation stated (no claim about real instruments, perception or audio analysis)? [Honesty, Spec §Assumptions]
- [x] CHK008 - Is the time base for the beat phase (tempo-derived seconds per step) defined unambiguously? [Clarity, Spec §Clarifications Q3]

## Strategy Requirements

- [x] CHK009 - Does each of the five strategies state an exact rule readable from its notes (pitches and velocities)? [Clarity, Spec §US2]
- [x] CHK010 - Are all seeded choices enumerated with their ranges and frequency (per run vs per bar)? [Completeness, Spec §Clarifications Q4]
- [x] CHK011 - Is the chord read by each strategy (bar downbeat vs note onset) and the "nearest the register middle" tie rule specified? [Clarity, Spec §Clarifications Q2]
- [x] CHK012 - Are minimum admissible-partial counts and the narrow-register behaviour specified? [Edge Case, Spec §Edge Cases]

## Errors, Locks, Offline, Licence

- [x] CHK013 - Are all typed errors and their triggers (bars, span, budget, no fundamental, too few partials, unknown id) listed? [Coverage, Spec §US3, §FR-008]
- [x] CHK014 - Is it stated that context chords are only read and that no network access or audio input occurs? [Coverage, Spec §Edge Cases, §FR-010]
- [x] CHK015 - Are new sources recorded with verification level and limitations, and is the provenance of fixture values stated? [Completeness, research.md]

## Regression and Distinctness

- [x] CHK016 - Are comparator strategies named and "fails" defined for FR-009? [Measurability, Spec §FR-009]
- [x] CHK017 - Are catalog growth (239 -> 244), append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003]
- [x] CHK018 - Are the evaluation contexts and seed count for SC-002 specified? [Clarity, Spec §SC-002]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked exact checkable properties per strategy with named comparators, the stiff-string and beat formulas with independent reference values, finite cycle lengths for the process strategies, exact theme-return equalities per form, and the energy model (density, dynamics, register only; no harmonic tension between chord and melody) with its closed-form bound. Catalog counts in these specs were corrected at merge to 239 -> 260 (constraint-search strategies withdrawn earlier); sources renumbered S112/S113 to avoid clashing with S110/S111.
