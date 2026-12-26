# Decisions Checklist: An atomic script decides on proposals only when it has ended well

**Purpose**: Quality of the requirements on when a decision counts, what a failed script leaves, and the borders to MG-4811 and MG-4929
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the code. The author ticks nothing.

## Requirement Completeness

- [ ] CHK001 Is the moment at which a decision takes effect defined for an accept and for a rejection? [Completeness, Spec §FR-003]
- [ ] CHK002 Is it specified what remains after a failed line, a stop and a refused commit? [Completeness, Spec §FR-004]
- [ ] CHK003 Is it specified what a person learns from the accept line before the commit? [Completeness, Spec §FR-008]
- [ ] CHK004 Is it specified which version an accepted proposal names? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 Is "the same rules" tied to codes and exit codes, so that it can be compared? [Clarity, Spec §FR-002]
- [ ] CHK006 Is it clear which version `--base` must name when an earlier line of the script changed the music? [Clarity, Spec §US2]
- [ ] CHK007 Is "still waits" the same state as before the script, without a trace of a decision? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 Do the recorded refusal (Edge Cases) and "every proposal must still wait" agree? [Consistency, Spec §FR-004]
- [ ] CHK009 Do the requirements agree with MG-4811 on what is said after a failed script? [Consistency, Spec §Assumptions]
- [ ] CHK010 Is the part that belongs to MG-4929 named, so that neither feature waits for the other? [Dependency, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are two decisions on one proposal in one script covered? [Coverage, Spec §FR-005]
- [ ] CHK012 Is a script with rejections only, which changes no music, covered? [Coverage, Spec §FR-003]
- [ ] CHK013 Is a decision that can't be recorded after the commit covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is an end of the program between the commit and the record of the decision addressed? [Gap]
- [ ] CHK015 Is a target other than the main line covered? [Edge Case, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK016 Can "the same as before" be measured for the main line and for the proposals? [Measurability, Spec §SC-001]
- [ ] CHK017 Is "exactly one new version" measurable when the accept is the only change? [Measurability, Spec §SC-002]

## Notes

- `/speckit-implement` reads the state of these boxes and changes none.
