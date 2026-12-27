# Low-Energy Profile Requirements Quality Checklist: MG-1423

**Purpose**: Unit tests for the requirements of the low-energy sequence profile
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are the low set size, the opener zone size and the tie rule all stated? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the break count defined so that an order's score is unambiguous? [Completeness, Spec §FR-003]
- [x] CHK003 - Are all members of the low-energy result listed (profile, low set with energies, zone, positions, breaks, keeps away)? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the unknown-profile message wording, including the new name, specified? [Completeness, Contract]

## Requirement Clarity

- [x] CHK005 - Is "measured energy" defined as one named reading? [Clarity, Spec §Assumptions]
- [x] CHK006 - Is the ranking of breaks against relation and seam violations stated precisely? [Clarity, Spec §FR-003, Research]

## Requirement Consistency

- [x] CHK007 - Do the spec, data model and contract use the same profile name and member names? [Consistency]
- [x] CHK008 - Is the "always avoidable" claim consistent with the set and zone sizes for every n >= 2? [Consistency, Spec §Clarifications, Research]

## Acceptance Criteria Quality

- [x] CHK009 - Are both planted faults (an order ignoring the energies; swapped energies) named with their expected rejection or change? [Acceptance Criteria, Spec §SC-002, §SC-003]
- [x] CHK010 - Can "byte-identical without the profile" be measured objectively? [Measurability, Spec §SC-004]

## Edge Cases, Dependencies and Constraints

- [x] CHK011 - Are fewer than two measured songs and equal energies covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is combination with a user profile file defined? [Edge Case, Spec §Clarifications]
- [x] CHK013 - Is it stated that the frozen catalogue and its freeze record are unchanged, and how the new name stays outside it? [Assumption, Spec §FR-001, Plan]
- [x] CHK014 - Is advisory, read-only behaviour stated, with no metric registry row? [Spec §FR-005]

## Notes

- Items are reviewed against spec.md, plan.md, research.md, data-model.md and the contract before analyze.
- Review 2026-12-22: 14 of 14 met against spec, plan, research, data model and contract (CHK008: n - ceil(n/3) >= ceil(n/3) for every n >= 2).
