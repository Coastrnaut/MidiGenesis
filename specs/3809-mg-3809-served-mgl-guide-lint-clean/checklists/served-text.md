# Served Text Checklist: MG-3809 the served MGL guide

**Purpose**: Requirements quality of the served reference, the unchanged prompts and the planted regression
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are all places that serve the reference to a person or a client listed? [Completeness, Spec §FR-001, §FR-002, §FR-005]
- [ ] CHK002 Is it stated for every plan prompt version whether its bytes may change? [Completeness, Spec §FR-004]
- [ ] CHK003 Is the wording of the guide pages covered by a requirement? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK004 Is "lints clean" defined so that two people measure the same thing? [Clarity, Spec §FR-003, Contract]
- [ ] CHK005 Is it clear which of the two texts is served, and that no third text is made? [Clarity, Clarifications]
- [ ] CHK006 Is the hash in the guide's description tied to the served text? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK007 Do the unchanged address and the changed content agree? [Consistency, Clarifications, Spec §FR-002]
- [ ] CHK008 Do the list of prompt versions in FR-004 and in the clarifications agree? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK009 Are the success criteria countable, with the value before the change? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK010 Is the planted regression named? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is the outcome for an empty or shortened served text defined? [Edge Case, Spec §FR-006]
- [ ] CHK012 Are line endings of the written file addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is the absence of network use required? [Coverage, Spec §FR-008]

## Dependencies & Assumptions

- [ ] CHK014 Is the dependency on the corrected reference of MG-3792 documented? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the marks and does not change them.
