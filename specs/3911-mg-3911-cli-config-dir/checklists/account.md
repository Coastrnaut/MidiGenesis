# Account Checklist: CLI config folder pass-through (MG-3911)

**Purpose**: check that the requirements for passing, recording and protecting the login folder are complete and clear
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the code is done.

## Pass-through

- [x] CHK001 Is it stated that sends and usage reads receive the same value? [Completeness, Spec §FR-001]
- [x] CHK002 Is the empty value defined? [Edge Case, Spec §FR-001]
- [x] CHK003 Is it stated that no other dropped variable is let through? [Clarity, Spec §FR-001]

## Recording and refusing

- [x] CHK004 Is it stated where the folder is recorded and when? [Completeness, Spec §FR-002]
- [x] CHK005 Are both directions of set against not set defined? [Coverage, Spec §FR-003]
- [x] CHK006 Are all moments listed at which the folder is compared? [Completeness, Spec §FR-003]
- [x] CHK007 Is the comparison rule exact (slashes, dots, upper and lower case)? [Clarity, Spec §Edge Cases, Clarifications]
- [x] CHK008 Does each refusal have one code and exit code? [Clarity, Spec §FR-003, §FR-004]
- [x] CHK009 Is it stated how a person changes the login on purpose? [Coverage, Spec §User Story 2]
- [x] CHK010 Is it stated which login a typed-in usage reading belongs to? [Gap, Spec §Assumptions]

## Privacy

- [x] CHK011 Are all forbidden actions on the folder listed, the check that it exists included? [Completeness, Spec §FR-005]
- [x] CHK012 Is the personal content of the path itself addressed? [Assumption, Spec §Assumptions]
- [x] CHK013 Is the API-key refusal stated for both cases? [Consistency, Spec §FR-006]

## Unchanged behaviour

- [x] CHK014 Can "as before" be checked objectively, earlier consents included? [Measurability, Spec §FR-007, §SC-004]
- [x] CHK015 Is the effect on other users of the same environment list stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the marks and does not change them.
- Reviewed item by item on 2026-12-22. CHK010 was a gap; an assumption was added to the spec. All others met as written.
