# Network-safety Requirements Checklist: Offline stops Claude Code (MG-4104)

**Purpose**: Unit tests for the requirements of MG-4104
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all Claude Code entry points (compose, verbs, Send of an earlier preview, the factory view) covered by a refusal requirement? [Completeness, Spec §FR-001..003] Note: FR-001 compose and verbs, FR-002 Send of an earlier preview, FR-003 factory arm and resolvers. (reader ae11, 2026-12-23: right)
- [x] CHK002 Is a requirement stated for a program already running when Offline is chosen? [Completeness, Spec §FR-004] Note: FR-004 and US2: ended, recorded cancelled, nothing resent. (reader ae11, 2026-12-23: right)
- [x] CHK003 Is the case of a window with no stored mode specified? [Coverage, Spec §FR-006, US3] Note: FR-006 and US3: no stored mode keeps the old route. (reader ae11, 2026-12-23: right)

## Requirement Clarity

- [x] CHK004 Is "no program starts" stated for every refusal? [Clarity, Spec §FR-001..003] Note: FR-001..003 each say no program starts. (reader ae11, 2026-12-23: right)
- [x] CHK005 Is the refusal's code and what its text must say defined? [Clarity, Spec §FR-005, US1/4] Note: net.offline; FR-005 and US1 scenario 4: Models > Network mode, Local only or Approved remote. (reader ae11, 2026-12-23: right)
- [x] CHK006 Is it clear when the mode is read (each send start, not once)? [Clarity, Spec §Clarifications] Note: Clarification 3: at every send start, from the settings file. (reader ae11, 2026-12-23: right)

## Requirement Consistency

- [x] CHK007 Is the no-resend and no-switch rule kept for refused and cancelled sends? [Consistency, Spec §FR-004, Edge Cases] Note: FR-004 nothing resent; Edge Cases: no switch to another provider or the offline planner. (reader ae11, 2026-12-23: right)
- [x] CHK008 Is the old-route rule consistent with the Offline default (an unset mode loads as Offline but is not refused)? [Consistency, Spec §FR-006, Clarifications] Note: Clarification 1 and FR-006 explain that only a stored Offline refuses although the default loads as Offline. (reader ae11, 2026-12-23: right)

## Acceptance Criteria Quality

- [x] CHK009 Are the success criteria counted (entry points, program starts, 10 s bound)? [Measurability, Spec §SC-001..SC-003] Note: SC-001 4 of 4 and 0 starts; SC-002 10 s and 1 start; SC-003 1 of 1. (reader ae11, 2026-12-23: right)
- [x] CHK010 Is a planted fault named? [Measurability, Spec §SC-004] Note: SC-004: the mode not read. (reader ae11, 2026-12-23: right)

## Edge Cases and Scope

- [x] CHK011 Are the uncovered cases (running factory batch, Local only, the command line) named rather than left silent? [Coverage, Spec §Edge Cases] Note: Edge Cases name the running factory batch (MG-4105), Local only (owner) and the command line (old route). (reader ae11, 2026-12-23: right)
- [x] CHK012 Is an invalid stored mode handled? [Edge Case, Spec §Edge Cases] Note: Edge Cases: an invalid stored mode loads as Offline and is refused. (reader ae11, 2026-12-23: right)

## Privacy and Test Isolation

- [x] CHK013 Do the requirements restrict tests to the stand-in program, no key and no network? [Security, Spec §FR-008] Note: FR-008: stand-in only, no key, no network. (reader ae11, 2026-12-23: right)
- [x] CHK014 Is the boundary with the usage-reader work stated (its code not touched)? [Dependency, Spec §FR-007] Note: FR-007: the usage-reader code is not touched. (reader ae11, 2026-12-23: right)

## Notes

- Reviewed item by item before tasks: 14/14 met, no spec change needed.
