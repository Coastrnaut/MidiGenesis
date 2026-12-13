# Option Requirements Checklist: No studio option is dropped

**Purpose**: Review whether the requirements are complete, clear and consistent
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-12 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Quality

- [X] CHK001 Are the program options listed one by one? [Completeness, Spec §Clarifications]
- [X] CHK002 Is "nearest" defined? [Clarity, Spec §Clarifications]
- [X] CHK003 Is the behaviour beside a request file defined? [Coverage, Spec §FR-004]
- [X] CHK004 Is the exit code consistent with the existing parameter check? [Consistency, Spec §FR-002]
- [X] CHK005 Can "reaches the command" be measured for every command? [Measurability, Spec §SC-001]

## Second pass against the program (2026-12-13)

- [X] CHK006 Is it defined what happens when an option for one value is given twice? [Gap, Spec §Edge Cases]
- [X] CHK007 Do FR-006 and FR-007 have acceptance scenarios? [Traceability, Spec §User Story 2]
- [X] CHK008 Does every example in the quickstart use values that the command accepts? [Consistency, quickstart.md]
- [X] CHK009 Is it defined which program options are accepted without having an effect? [Clarity, Spec §Edge Cases]

## Notes

- CHK001 and CHK002 were answered in the clarifications; no other change was needed.
- 2026-12-13 second pass: every mark was removed and set again after reading spec, code and test. CHK006, CHK007 and CHK008 were not met: the last value counts
  (new edge case), two acceptance scenarios were missing, and the quickstart used 1 iteration where the command takes at least 2. FR-007 did not say that it also holds for `mgl` and `judge`.
