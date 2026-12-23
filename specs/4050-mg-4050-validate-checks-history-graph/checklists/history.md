# History Check Checklist: validate, health and the write guard report damage in the history graph

**Purpose**: Requirements quality for MG-4050
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all three places (validate, health, the write guard) given a requirement? [Completeness, Spec §FR-001..003]
- [ ] CHK002 - Are the writing commands that get the guard named or bounded? [Completeness, Spec §FR-003, Contract]
- [ ] CHK003 - Are the ways to get the music out listed concretely (read-only, export, backup restore) with where to run them? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 - Is the problem line's form (`history: <code> <subject>: <detail>`) defined? [Clarity, Spec §FR-001]
- [ ] CHK005 - Is the rule for a remark (not damage) defined, with the source of its list? [Clarity, Spec §FR-005, Clarifications]
- [ ] CHK006 - Is it said whether the guard uses the full or the cheap check? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK007 - Do the exit values agree across validate (5), health (5) and the existing guard refusal? [Consistency, Spec §FR-001, §FR-002, Contract]
- [ ] CHK008 - Is "nothing changes for clean songs" consistent with the survey requirement? [Consistency, Spec §FR-005, §FR-007]

## Acceptance Criteria Quality

- [ ] CHK009 - Are SC-001..004 measurable (counts and a byte comparison)? [Measurability, Spec §SC]
- [ ] CHK010 - Is the planted fault named for the tests? [Acceptance Criteria, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are read-only commands required to keep working on a damaged song? [Coverage, Spec §FR-006, §US2.2]
- [ ] CHK012 - Are unreadable history, several findings, a held song and a long history covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is the survey's input set defined (fixtures, old formats, flow songs)? [Coverage, Spec §FR-005, Research R1]

## Non-Functional

- [ ] CHK014 - Is it required that the checks never write, repair or delete? [Non-Functional, Spec §FR-008, §SC-003]
- [ ] CHK015 - Is the cost of the full check in the guard addressed (once per command, time recorded)? [Performance, Spec §Edge Cases, Research R2]

## Dependencies & Assumptions

- [ ] CHK016 - Are the neighbouring ids (MG-4049 studio guard, MG-4114, MG-564 G3, MG-2782) placed out of scope? [Assumption, Spec §Assumptions]
