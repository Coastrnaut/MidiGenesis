# CLI Contract and Error Handling Checklist: MG-3748

**Purpose**: Unit tests for the requirements of the lane-code, hook-selector and occurrences-list CLI changes
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all commands that must accept lane codes listed by name? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Are all accepted forms of a `--hook` item enumerated with their exact syntax? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is the output line format of `occurrences list` fully specified, including missing values and the final count line? [Completeness, Spec §FR-008]
- [ ] CHK004 - Is the documentation (usage) update for the new forms required? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK005 - Is "placement pass" defined precisely enough to number passes without ambiguity? [Clarity, Spec §FR-005]
- [ ] CHK006 - Is the bar numbering (base, inclusive range, held notes) defined? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK007 - Is the rule for telling a logical id from a pattern name stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK008 - Is the bad-argument exit code consistent with the group's exit-code feature (MG-3749)? [Consistency, Spec §FR-003, §Assumptions]
- [ ] CHK009 - Is the backward compatibility of existing lock files and logical-id-only calls stated? [Consistency, Spec §FR-009]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are error outcomes defined for unknown lanes, empty selections, out-of-range K, malformed ranges and missing or mismatching MIDI? [Coverage, Spec §FR-007]
- [ ] CHK011 - Is the behaviour for untraced rows (no logical id) defined for both list and lock? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is the case of a pattern used by several lanes addressed? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK013 - Can each acceptance criterion AC-1..AC-3 be checked objectively on a planted fixture? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK014 - Is the "nothing written" guarantee on refusal stated for the lock output? [Measurability, Spec §FR-003, §FR-007]

## Non-Functional and Assumptions

- [ ] CHK015 - Are output size limits stated for the new list output? [Non-Functional, Spec §FR-008]
- [ ] CHK016 - Is the use of only planted synthetic inputs stated as an assumption? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
