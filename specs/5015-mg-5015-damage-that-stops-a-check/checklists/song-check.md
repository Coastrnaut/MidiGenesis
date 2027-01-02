# Song Check Checklist: Damage that stops a check is named, and a stopped change can be put right

**Purpose**: Review whether the requirements for the answers of a check and for a stopped change are complete, clear and measurable
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer found the requirements-quality criterion satisfied; it does not mean that implementation work is complete.

## Requirement Completeness

- [ ] CHK001 Is it stated for every user of the check which of the two answers it gets? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Are the words, the code and the exit code of the answer about a stopped change given? [Completeness, Spec §FR-003, New wording]

## Requirement Clarity

- [ ] CHK003 Is damage that stops a check told apart from a song that can't be read now? [Clarity, Background, Edge Cases]
- [ ] CHK004 Is it clear who takes a stopped change back, when, and what is lost by it? [Clarity, Spec §FR-004, §FR-005, Clarifications]

## Requirement Consistency

- [ ] CHK005 Does "reading commands change nothing" hold in every requirement? [Consistency, Spec §FR-003, Clarifications]
- [ ] CHK006 Do the requirements agree with MG-4909 (older format) and MG-4961 (no upgrade of a damaged song)? [Consistency, Background, Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK007 Can "refuse as before" and "the same music" be measured? [Measurability, Spec §SC-002, §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK008 Are damage together with a stopped change, a cancelled opening and a song that is open elsewhere specified? [Coverage, Edge Cases]
- [ ] CHK009 Is a folder in which nothing can be changed covered or handed to a named feature? [Coverage, Edge Cases]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
