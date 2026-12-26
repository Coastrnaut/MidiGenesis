# Money Truth Checklist: After a crash the studio says what an AI run sent (MG-4783)

**Purpose**: Judge whether the requirements about sent and charged requests are complete, unambiguous and testable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to the reviewer. `[x]` means that the requirement's wording is good enough; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Are all conditions named under which "nothing was sent" may be said about a run? [Completeness, Spec §FR-002]
- [ ] CHK002 Is a requirement defined for each state of the records: complete, incomplete, unreadable? [Completeness, Spec §FR-002, §FR-004]
- [ ] CHK003 Is it specified what is said about a run that sent something and can't be resumed? [Completeness, Spec §FR-005]
- [ ] CHK004 Is a run started from the brief, which keeps no plan, covered? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 Is "without a saved answer" defined so that refused, lost and repeated requests can each be counted in one way only? [Clarity, Spec §Edge Cases]
- [ ] CHK006 Is it clear whether answered requests are described as charged? [Ambiguity, Spec §FR-003]
- [ ] CHK007 Is the difference between "opening it sent nothing" and "nothing was sent" explained? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 Do the requirements for the restored session's line agree with those for a run without a saved session? [Consistency, Spec §FR-006]
- [ ] CHK009 Does the text for a model that does not charge agree with the counts demanded for every run? [Consistency, Spec §FR-003, §FR-008]

## Acceptance Criteria Quality

- [ ] CHK010 Can the shown counts be compared with a number known independently of the records? [Measurability, Spec §SC-001]
- [ ] CHK011 Are the three end points (before the first request, after a request, after an answer) each tied to an expected text? [Acceptance Criteria, Spec §User path]

## Edge Cases and Non-Functional

- [ ] CHK012 Is it specified that opening the song sends nothing, asks for no provider and changes nothing? [Coverage, Spec §FR-007, §SC-003]
- [ ] CHK013 Is the treatment of another run's requests in the same song defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the dependency on the records of MG-4749 stated, and what holds for runs from before it? [Dependency, Spec §Assumptions]
