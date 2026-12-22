# Network-safety Requirements Checklist: Offline stops Claude Code (MG-4104)

**Purpose**: Unit tests for the requirements of MG-4104
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all Claude Code entry points (compose, verbs, Send of an earlier preview, the factory view) covered by a refusal requirement? [Completeness, Spec §FR-001..003]
- [ ] CHK002 Is a requirement stated for a program already running when Offline is chosen? [Completeness, Spec §FR-004]
- [ ] CHK003 Is the case of a window with no stored mode specified? [Coverage, Spec §FR-006, US3]

## Requirement Clarity

- [ ] CHK004 Is "no program starts" stated for every refusal? [Clarity, Spec §FR-001..003]
- [ ] CHK005 Is the refusal's code and what its text must say defined? [Clarity, Spec §FR-005, US1/4]
- [ ] CHK006 Is it clear when the mode is read (each send start, not once)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 Is the no-resend and no-switch rule kept for refused and cancelled sends? [Consistency, Spec §FR-004, Edge Cases]
- [ ] CHK008 Is the old-route rule consistent with the Offline default (an unset mode loads as Offline but is not refused)? [Consistency, Spec §FR-006, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK009 Are the success criteria counted (entry points, program starts, 10 s bound)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK010 Is a planted fault named? [Measurability, Spec §SC-004]

## Edge Cases and Scope

- [ ] CHK011 Are the uncovered cases (running factory batch, Local only, the command line) named rather than left silent? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is an invalid stored mode handled? [Edge Case, Spec §Edge Cases]

## Privacy and Test Isolation

- [ ] CHK013 Do the requirements restrict tests to the stand-in program, no key and no network? [Security, Spec §FR-008]
- [ ] CHK014 Is the boundary with the usage-reader work stated (its code not touched)? [Dependency, Spec §FR-007]

## Notes

- Reviewed item by item before tasks; see the notes after review.
