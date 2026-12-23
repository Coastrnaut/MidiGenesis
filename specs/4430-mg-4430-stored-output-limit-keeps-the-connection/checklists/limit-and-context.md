# Limit and Context Requirements Checklist: A stored output limit keeps the local connection's values

**Purpose**: Are the requirements on the stored values, the note and the requests complete, clear and consistent?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: A box belongs to the reader who did not write the spec. `[x]` means that the requirement is well written, not that the code is done.

## Requirement Completeness

- [ ] CHK001 Are all four values named that must stay when a limit is stored? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it said for the storing, the reading and the request what happens while the numbers do not fit? [Completeness, Spec §FR-001, FR-002, FR-004]
- [ ] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009]
- [ ] CHK004 Is every place listed in which the limit may still be lowered by the program? [Completeness, Spec §FR-007, Clarifications]

## Requirement Clarity

- [ ] CHK005 Is "does not fit" defined, with the case of two equal numbers and the unknown context length? [Clarity, Spec §Edge Cases]
- [ ] CHK006 Is the difference between a damaged value and a value that does not fit unambiguous? [Clarity, Spec §FR-003, US1]
- [ ] CHK007 Is it stated what the note must contain and where it is shown? [Clarity, Spec §FR-005, Clarifications]

## Requirement Consistency

- [ ] CHK008 Do the requirements agree with the contract of MG-4318, "everything not named in a row stays as it is stored"? [Consistency, Spec §FR-008]
- [ ] CHK009 Do the note and the refusal of a single request say the same about what is not sent? [Consistency, Spec §FR-004, FR-005]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are the saves covered that worked until now only because the values were thrown away? [Coverage, Spec §US3]
- [ ] CHK011 Are values that were lost earlier, and an older program on the same settings, covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is it stated what the panel says when another reason stops requests at the same time? [Coverage, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK013 Can each success criterion be counted? [Measurability, Spec §SC-001 to SC-005]
- [ ] CHK014 Is each planted fault tied to one requirement? [Measurability, Spec §SC-005]

## Notes

- `/speckit-implement` reads the state of these boxes and does not change it.
