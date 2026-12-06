# Build Requirements Quality Checklist: Explanation consistency across seeds and repeats

**Purpose**: Merge-gate review of the MG-749 requirements (completeness, clarity, consistency, R6-061 exit semantics,
traceability, determinism)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the code is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 Are all three measures (repeat identity, flips across seeds, mock map stability) specified with their outputs? [Completeness, Spec §FR-001, §FR-002, §FR-004]
- [ ] CHK002 Is the set of metrics and slice kinds covered stated? [Completeness, Spec §FR-003]
- [ ] CHK003 Are the output fields (seeds, pairs, totals, repeat identity, mock block) listed? [Completeness, Contract]
- [ ] CHK004 Are the constructed fixtures and their expected counts named as evidence? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK005 Is "unchanged slice" defined with key fields and a numeric precision? [Clarity, Spec §FR-002, §Clarifications]
- [ ] CHK006 Is "flagged" tied to a stated threshold and rule? [Clarity, Spec §FR-002]
- [ ] CHK007 Is the rate's denominator and its value when no slice is unchanged stated? [Clarity, Spec §FR-002]
- [ ] CHK008 Is the "statement map" defined (fields, order-free comparison) and what a mock seed may vary? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK009 Are default seeds consistent between clarification, FR-005, plan and contract? [Consistency, Spec §FR-005, Plan §D5]
- [ ] CHK010 Is the "flip is not a bug" stance consistent between FR-007, the clarifications and the output note? [Consistency, Spec §FR-007]

## Error and Exit-Code Semantics (R6-061)

- [ ] CHK011 Is every usage error (fewer than two seeds, bad or duplicate seed, positional words, no song, non-MGL input) mapped to exit 2? [Completeness, Spec §FR-005, Plan §D5]
- [ ] CHK012 Are io (3), parse (4) and validation (5) failures of the song mapped to codes? [Completeness, Contract]

## Determinism and Scenario Coverage

- [ ] CHK013 Is byte-identical output required with clock, path and machine data excluded? [Measurability, Spec §FR-006, §SC-003]
- [ ] CHK014 Are edge cases covered: slice known in one seed only, identical scores, phrase boundaries that move? [Coverage, Spec §Edge Cases, Plan §Known issues]
- [ ] CHK015 Is the measured song for repeat identity and mock stability (which seed's score) stated? [Gap, Plan §D5]

## Non-Functional, Traceability, Dependencies

- [ ] CHK016 Are offline, 0 USD and mock labelling stated and measurable? [Measurability, Spec §FR-008, §SC-004]
- [ ] CHK017 Do the two named tests trace to SC-001..SC-005? [Traceability, Spec §SC-005]
- [ ] CHK018 Are dependencies on the critic, localisation and the MG-747 guard stated? [Dependency, Spec §Assumptions]
