# Requirements Quality Checklist: MG-1568 clip fit

**Purpose**: Check that the clip, the fit bounds and the fallbacks are defined and testable.
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement-quality item met. It says nothing about implementation. `/speckit-implement` reads these markers but never changes them.

## Clip definition

- [ ] CHK001 Is "a clip selected" defined in terms the roll already has (track, region), and marked as our reading? [Clarity, Spec §Clarifications, Assumptions]
- [ ] CHK002 Is a song without sections covered by the definition? [Edge Case, Spec §Edge Cases]

## Fit bounds

- [ ] CHK003 Are the time bounds (region, not only the notes) and pitch bounds (all the clip's notes) both specified? [Completeness, Spec §Clarifications]
- [ ] CHK004 Is the margin rule tied to the existing fits rather than left open? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is a region wider than the widest zoom addressed with its status text? [Edge Case, Spec §Edge Cases, Plan §Design 3]

## Fallbacks and status lines

- [ ] CHK006 Are the no-selection and not-one-clip cases each given an outcome and an exact status line? [Completeness, Spec §US1 scenarios 2-3]
- [ ] CHK007 Is it stated that Z is unchanged and why X carries the change? [Consistency, Spec §Clarifications, Research R2]
- [ ] CHK008 Is the effect on playback follow stated? [Coverage, Spec §Clarifications]

## Plant and user's way

- [ ] CHK009 Is the planted fault named with the scenario it must fail? [Measurability, Spec §US1 scenario 4]
- [ ] CHK010 Does the ledger test go through the roll as the musician uses it? [Coverage, Spec §FR-003]
- [ ] CHK011 Are the existing fit tests that must stay unchanged named? [Completeness, Spec §SC-002, Plan]

## Notes

- Items stay open for the reviewer.
