# Rhythm Checklist: MG-2072 AC-4

**Created**: 2026-12-12 | **Feature**: [spec.md](../spec.md)

- [x] CHK001 Is the largest shift given as a number? [FR-003, contract]
- [x] CHK002 Is it said which MIDI notes belong to which drum? [Contract]
- [x] CHK003 Are the bar line, the song's start and locked hits covered? [FR-004, FR-005, Edge Cases]
- [x] CHK004 Is the origin of the values stated, and that no data set is used? [FR-009, R2]
- [x] CHK005 Is "same shift in every bar" decided with a reason? [Clarifications, R3]
- [x] CHK006 Is the old output protected? [FR-006, SC-003]
- [x] CHK007 Is there no claim about the sound? [FR-009]

Evaluated on 2026-12-12.

## Questions added in the run of its own (2026-12-13)

- [x] CHK008 Is it written what limits the offset after it is drawn (bar line, locked hit, order of hits, velocity limits)? [Completeness, Spec FR-002, A-001]
- [x] CHK009 Is it said whether hits that overlapped before may overlap afterwards? [Clarity, Spec FR-005, A-002]
- [x] CHK010 Does 'in proportion' have a rule that can be calculated, with rounding? [Measurability, Spec FR-003, A-003]
- [x] CHK011 Are hits closer together than the largest shift covered? [Edge Case, A-002]
- [x] CHK012 Is the place in the bar defined for a metre that changes? [Edge Case, A-004]
- [x] CHK013 Is it said what reproducing a stored song uses and shows? [Completeness, Spec FR-008, A-005]
- [x] CHK014 Do the amendment and the contract give the same formula? [Consistency, contract]

Evaluated again on 2026-12-13 against spec, contract and amendment 001. CHK014 was not met at first: the contract had no rounding and no limits; added.
