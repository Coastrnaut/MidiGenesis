# Import Correctness Checklist: ABC text after the end of a tune

**Purpose**: Validate that the requirements for where an imported ABC tune ends are complete, clear and testable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is the point where a tune ends defined for every state of the reader (header, tune, after the tune)? [Completeness, Spec §FR-001, Data Model]
- [ ] CHK002 Is what happens to each kind of line after the end (text, field-like text, `X:`, comment, formatting line) specified? [Completeness, Spec §FR-002, §FR-003, Edge Cases]
- [ ] CHK003 Is the case of a tune that ends before any music specified? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK004 Is the user reference that must state the rule named? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "empty line" defined precisely enough to cover lines with only spaces, tabs or a carriage return (files with Windows line ends)? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK006 Is the exact report wording, including the line it names, given? [Clarity, Spec §FR-002, Contract]
- [ ] CHK007 Is the planted fault `text-as-notes` described so that a reader knows what the check is given and what must fail? [Clarity, Spec §FR-007, §SC-004]

## Requirement Consistency

- [ ] CHK008 Do the spec's report wording and the contract's wording match? [Consistency, Spec §FR-002, Contract]
- [ ] CHK009 Is the second-tune refusal the same before and after the change (same message, line named, nothing written)? [Consistency, Spec §FR-003, US2]

## Acceptance Criteria Quality

- [ ] CHK010 Can SC-001 to SC-004 each be measured by a count from one run? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK011 Does SC-002 name which existing inputs must keep their plan text? [Measurability, Spec §SC-002, Plan §Goldens]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are the primary (tune plus text), alternate (no text) and exception (second tune) flows each given as Given/When/Then? [Coverage, Spec §US1, §US2]
- [ ] CHK013 Is a comment-only line inside the tune covered so that it does not end the tune? [Edge Case, Spec §FR-004, US1/3]
- [ ] CHK014 Are several text lines and several empty lines after the tune covered (count and first line)? [Edge Case, Spec Edge Cases]

## Dependencies, Assumptions and the User's Way

- [ ] CHK015 Is the test through the real `midigenesis mgl import` command required, not only a core check? [Coverage, Spec §FR-007, Assumptions]
- [ ] CHK016 Is it stated that the gated MG-1600 contract is not edited and where the new rule is written instead? [Assumption, Spec Assumptions, Contract]
- [ ] CHK017 Is the offline, no-spend rule stated? [Constraint, Spec §FR-007]

## Notes

- Items are reviewed one by one in the next commit.
