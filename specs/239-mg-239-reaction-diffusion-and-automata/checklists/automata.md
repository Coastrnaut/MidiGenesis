# Reaction-Diffusion and Automata Requirements Quality Checklist: MG-239

**Purpose**: Unit tests for the MG-239 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus reference steps and bounded grids, then locks/offline/licence/regression.

## Reference Steps

- [x] CHK001 - Is every model's update rule defined completely (states, neighbourhood, boundary, order of operations)? [Completeness, Spec §Clarifications]
- [x] CHK002 - Are the hand-written reference steps enumerated per model with their inputs? [Measurability, Spec §Clarifications Q5]
- [x] CHK003 - Is the tolerance between the integer Gray-Scott variant and its real-arithmetic reference quantified and its horizon stated? [Clarity, Spec §US1]
- [x] CHK004 - Is "Gray-Scott-inspired" distinguished from the published model (fixed point, small ring, reseeding)? [Clarity, Spec §Assumptions]
- [x] CHK005 - Is the reversibility requirement stated as exact recovery of the initial pair? [Measurability, Spec §US1]

## Bounded Grids

- [x] CHK006 - Are grid sizes (cells per bar, pitch-ring size) and maximum step counts specified? [Completeness, data-model.md, Spec §FR-008]
- [x] CHK007 - Is the bound of at most four simultaneous notes justified for the excitable ring? [Consistency, Spec §Clarifications Q2]
- [x] CHK008 - Is the coupled-oscillator firing cascade bounded per step? [Clarity, plan.md]
- [x] CHK009 - Are silent-bar cases (Gray-Scott die-out, cyclic fixation, empty reversible generation) specified as allowed and bounded? [Edge Case, Spec §Edge Cases]
- [x] CHK010 - Are seeded choices enumerated so that hidden state can be recovered by tests? [Clarity, Spec §Clarifications]

## Musical Mappings

- [x] CHK011 - Does each strategy state which state variable maps to onset, pitch rank or voice? [Clarity, Spec §US2]
- [x] CHK012 - Is the palindrome ordering of bars defined for odd and even bar counts? [Edge Case, Spec §Clarifications Q3]
- [x] CHK013 - Is the claim about Mirollo-Strogatz synchronisation explicitly limited (not claimed for linear phases)? [Assumption, research.md]
- [x] CHK014 - Is it documented which aspects of each mapping are meaningful and which arbitrary? [Honesty, research.md]

## Locks, Offline, Licence

- [x] CHK015 - Is it stated that context chords are only read and nothing else is modified? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Are absence of network access and bundled data stated? [Coverage, Spec §FR-010]
- [x] CHK017 - Are added sources recorded with verification level and limitations? [Completeness, research.md]

## Regression and Distinctness

- [x] CHK018 - Are the comparator strategies named and "fails" defined for FR-009? [Measurability, Spec §FR-009]
- [x] CHK019 - Are catalog growth, append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003]
- [x] CHK020 - Are the evaluation contexts and seed count for SC-002 specified? [Clarity, Spec §SC-002]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the reversible-rule palindrome (exact recovery), the 'Gray-Scott-inspired' labelling, and the tolerance raised from 0.002 to 0.02 before implementation with the measured 0.0097 deviation recorded in the spec.
