# Keys Checklist: The connect test reads its practice key back first

**Purpose**: Check that the requirements about the practice key are complete and clear
**Created**: 2027-01-01 | **Feature**: [spec.md](../spec.md). The boxes belong to an independent reader.

## Completeness and clarity

- [ ] CHK001 Is it said which key and which store the check may use, and which it must never open? [Completeness, FR-004]
- [ ] CHK002 Is it said that no part of a key and no part of the returned text may be in a failure? [Clarity, FR-003]
- [ ] CHK003 Is the moment of the check fixed, after storing and before the first preflight? [Clarity, FR-001]
- [ ] CHK004 Are "nothing came back" and "another text came back" told apart? [Completeness, FR-002]

## Coverage

- [ ] CHK005 Is it said what becomes of the practice key when the check fails? [Edge Cases]
- [ ] CHK006 Is the case named in which the key is lost after the check? [Edge Cases]
- [ ] CHK007 Is the second test that stores a practice key named, and is it said that it gets the same check? [Scope, Clarifications]

## Consistency and measurability

- [ ] CHK008 Do the spec's input and assumptions avoid the claim that the fault of gate 8 is mended? [Consistency, Assumptions]
- [ ] CHK009 Can SC-001 and SC-003 be decided from the text of a failed run alone? [Measurability]

## Notes

- A tick means that the reader finds the requirement well written. It doesn't mean that the code is right. The builder ticks nothing.
