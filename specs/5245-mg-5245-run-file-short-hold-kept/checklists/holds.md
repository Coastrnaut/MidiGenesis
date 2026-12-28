# Holds Checklist: no song twice, no save lost, no frozen window

**Purpose**: An outside judge checks whether the requirements are complete, clear and testable. Questions about the text, not about the program.
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It says nothing about finished work. The author ticks nothing here. Source of every tick: the outside reader's report `converge-5245.md`, section 11, 27 December 2026.

## Requirement Completeness

- [x] CHK001 Is every kind of run file named that can be held, with what happens to it? [Completeness, Spec §Key Entities, FR-004, FR-011]
- [x] CHK002 Is each answer of a look at the lock (own name, other name, unreadable, gone) tied to one outcome? [Completeness, Spec §FR-005 to FR-008, Edge Cases]
- [x] CHK003 Is it defined what happens to songs under way when the runner gives up or loses the folder? [Completeness, Spec §FR-008, Clarifications]
- [x] CHK004 Is a text required for every way in which a long hold ends a run, a backup, an upgrade or a restore? [Completeness, Spec §FR-003, FR-008, FR-011, FR-012]

## Requirement Clarity

- [x] CHK005 Is every wait given as a number: batch, window, lock without renewal, takeover, next try, the line for the person? [Clarity, Spec §FR-001, FR-006, FR-008, FR-010, FR-013]
- [x] CHK006 Is it clear which failures are waited for and which are answered at once? [Clarity, Spec §FR-002, FR-004]
- [x] CHK007 Is "the window's own thread" clear enough to say for a backup and for a batch which limit holds? [Ambiguity, Spec §FR-001, US4]
- [x] CHK008 Is it clear from when the 120 seconds count: from the last success or from the first failure? [Clarity, Spec §FR-008, Clarifications]

## Requirement Consistency

- [x] CHK009 Do 90 seconds, 120 seconds and the 2.5 seconds of a save fit together, so that no song can start when a takeover is allowed? [Consistency, Spec §FR-006, FR-008, FR-009]
- [x] CHK010 Does the wait of FR-001 agree with "a waiting song holds up nobody for longer than a second"? [Consistency, Spec §FR-006]
- [x] CHK011 Do the ledger's AC-1 to AC-6 each have a requirement or a recorded reason? [Traceability, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK012 Is a real takeover covered between two songs, during a hold, while a song waits, and at the same moment as a late renewal? [Coverage, Spec §US2]
- [x] CHK013 Is the computer's standby covered? [Coverage, Spec §Clarifications, Edge Cases]
- [x] CHK014 Is the start after a stop that was caused by a hold covered, with the count of sends? [Recovery, Spec §US3]
- [x] CHK015 Are Linux and macOS covered, where an open file blocks nothing? [Coverage, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK016 Can each success criterion fail, and is there a planted fault that makes it fail? [Measurability, Spec §SC-001 to SC-006]
- [x] CHK017 Is "no longer than before without a hold" measurable as written? [Measurability, Spec §SC-006]

## Dependencies and Assumptions

- [x] CHK018 Are the limits of the protection stated: two computers with different clocks, a lock deleted by hand? [Assumption, Spec §Edge Cases, Out of scope]
