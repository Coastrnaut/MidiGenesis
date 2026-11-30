# Dynamical Systems Requirements Quality Checklist: MG-238

**Purpose**: Unit tests for the MG-238 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus numeric references and bounded determinism, then locks/offline/licence/regression.

## Numeric References

- [x] CHK001 - Is every system identified by its published equations, fixed parameter values and a cited primary source? [Completeness, Spec §US1, research.md]
- [x] CHK002 - Is each "independent numeric reference" defined with a construction that differs from the generator and a numeric tolerance? [Measurability, Spec §Clarifications]
- [x] CHK003 - Are the integration step, transient length and sampling stride stated for both flows? [Clarity, data-model.md]
- [x] CHK004 - Is the horizon over which chaotic orbits are compared bounded and justified (error growth)? [Clarity, Spec §Clarifications, Gap]
- [x] CHK005 - Are the exact identities (tent periodic orbits, Thomas cyclic symmetry, circle-map monotonicity) stated as exact rather than tolerance checks? [Consistency, Spec §US1]

## Bounded Determinism

- [x] CHK006 - Is "finite" quantified by a maximum step count and fixed iteration counts for every system? [Measurability, Spec §FR-009, §Clarifications]
- [x] CHK007 - Are the seeded choices enumerated exactly (sets and index ranges) so the mapping can be recovered? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the determinism claim limited correctly (per platform, not bit-exact across compilers)? [Assumption, Spec §Assumptions]
- [x] CHK009 - Is behaviour for a non-finite state specified with a typed error? [Edge Case, Spec §FR-009]
- [x] CHK010 - Are the declared quantisation bounds and clamping rule specified for every mapped coordinate? [Completeness, Spec §Clarifications]

## Musical Mappings

- [x] CHK011 - Does each strategy name exactly which coordinate drives which musical dimension? [Clarity, Spec §US2]
- [x] CHK012 - Is the at-most-one-onset-per-step guarantee of the circle map justified by stated parameter bounds? [Consistency, Spec §Edge Cases]
- [x] CHK013 - Are zone boundaries (halves, thirds) defined exactly, including the 12-semitone register? [Clarity, data-model.md]
- [x] CHK014 - Is it documented which aspects of each mapping are meaningful and which are arbitrary? [Honesty, research.md]

## Locks, Offline, Licence

- [x] CHK015 - Is it stated that context chords (locked or not) are only read and no other track is touched? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Is the absence of network access and of bundled data stated? [Coverage, Spec §FR-011]
- [x] CHK017 - Are new sources recorded with verification level, limitations and provenance? [Completeness, research.md]

## Regression and Distinctness

- [x] CHK018 - Are the comparator strategies for the distinctness matrix named and is "fails" defined (at least one seed and context)? [Measurability, Spec §FR-010]
- [x] CHK019 - Are catalog count change, append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003]
- [x] CHK020 - Are the five evaluation contexts and seed count specified for SC-002? [Clarity, Spec §SC-002]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the independent numeric references (finer-step RK4 within 1e-4, Thomas symmetry, Ikeda Jacobian 0.81, standard-map area preservation), bounded step counts, and that determinism is claimed per platform only.
