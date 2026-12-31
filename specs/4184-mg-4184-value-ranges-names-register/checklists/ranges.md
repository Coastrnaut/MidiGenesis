# Requirements Quality Checklist: REGISTER moves and the settings not tried

**Purpose**: Judge whether the MG-4184 requirements for REGISTER moves, the `not tried` line and unchanged notes are
complete, clear and testable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reviewer who did not write the spec judged the item met. The author leaves every box open
(the lead's rule of 2026-12-22); `/speckit-implement` reads these boxes and never changes them.

## Requirement Completeness

- [x] CHK001 (2026-12-30, closeout/reads-g22-c.md: FR-001 and clarification 1: 13 values from -6 to +6, 0 included) - Are the REGISTER values to try stated as an exact set (how many, which, the own value included)? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 (2026-12-30, closeout/reads-g22-c.md: clarification 2 and FR-001: both ends together) - Is it stated whether both REGISTER ends move together or each on its own? [Completeness, Spec §Clarifications]
- [x] CHK003 (2026-12-30, closeout/reads-g22-c.md: FR-002 gives the line and its numbers) - Is the exact text of the REGISTER line given, with what its numbers mean (semitones, the own value 0)? [Completeness, Spec §FR-002]
- [x] CHK004 (2026-12-30, closeout/reads-g22-c.md: FR-003 and the contract's exact line) - Is the exact form of the `not tried` line given (prefix, separator, order, position in the output)? [Completeness, Spec §FR-003]
- [x] CHK005 (2026-12-30, closeout/reads-g22-c.md: FR-003; the list rebuilt by hand from docs/mgl/grammar.md gives the same 18 words) - Is the source of the `not tried` words named precisely enough that a reader can rebuild the list from the grammar's keyword table? [Completeness, Spec §FR-003, Spec §US2]

## Requirement Clarity

- [x] CHK006 (2026-12-30, closeout/reads-g22-c.md: FR-002, last clause) - Is "a value that changes nothing is named" defined as the range line around the own value, so a reader knows what "named" means? [Clarity, Spec §US1]
- [x] CHK007 (2026-12-30, closeout/reads-g22-c.md: third assumption) - Is "same notes" the same comparison the command already uses for the other settings (every track's notes), with no new meaning? [Clarity, Assumption]
- [x] CHK008 (2026-12-30, closeout/reads-g22-c.md: second assumption and clarification 4) - Is it clear that the `not tried` line describes the command and is the same for every plan? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK009 (2026-12-30, closeout/reads-g22-c.md: FR-001, clarification 1 and the plan agree) - Do FR-001, the Clarifications and the plan agree on 13 values for REGISTER while the other settings keep 11? [Consistency, Spec §FR-001, Plan §Design]
- [x] CHK010 (2026-12-30, closeout/reads-g22-c.md: clarification 3, the last edge case and the plan give the same order) - Does the order of a track's REGISTER within the 40-number limit agree between the Clarifications, the Edge Cases and the plan? [Consistency]
- [x] CHK011 (2026-12-30, closeout/reads-g22-c.md: plan, Constitution Check, third point) - Is the changed count in the existing honesty check (a REGISTER now counts as a number) named as an intended output change, not a note change? [Consistency, Plan §Constitution Check]

## Acceptance Criteria Quality

- [x] CHK012 (2026-12-30, closeout/reads-g22-c.md: SC-001 with the line of FR-002 and the plan of US1) - Can SC-001 be judged without listening (a stated plan, a stated line, a planted fault)? [Measurability, Spec §SC-001]
- [x] CHK013 (2026-12-30, closeout/reads-g22-c.md: SC-002: all tried or named, nothing else named) - Is SC-002 stated as a two-way check (every setting tried or named, nothing else named)? [Measurability, Spec §SC-002]
- [x] CHK014 (2026-12-30, closeout/reads-g22-c.md: SC-003: 0 changed bytes in two named files) - Is SC-003 tied to an observable comparison (the notes or bytes of the test plan before and after the command)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK015 (2026-12-30, closeout/reads-g22-c.md: first edge case and FR-001) - Are moves past MIDI 0 or 127 covered, with what they count as? [Edge Case, Spec §Edge Cases]
- [x] CHK016 (2026-12-30, closeout/reads-g22-c.md: second edge case, FR-004 and the contract's last paragraph) - Is a plan that does not compile covered (no REGISTER line and no `not tried` line, exit code as today)? [Coverage, Contract §output.md]
- [x] CHK017 (2026-12-30, closeout/reads-g22-c.md: US1.2 and the fourth edge case) - Is a track without REGISTER covered? [Coverage, Spec §US1 scenario 2]
- [x] CHK018 (2026-12-30, closeout/reads-g22-c.md: third edge case; the grammar has REGISTER as a TRACK item only) - Are REGISTER changes inside IN overrides addressed (the grammar has none, so nothing to try)? [Coverage, Gap]

## Dependencies and Assumptions

- [x] CHK019 (2026-12-30, closeout/reads-g22-c.md: first assumption) - Is the limit "command output only, not the song sheet or the AI's prompt" stated? [Assumption, Spec §Assumptions]
- [x] CHK020 (2026-12-30, closeout/reads-g22-c.md: fourth assumption and the plan's constraints) - Is "no grammar change" stated, and does the design need none? [Dependency, Spec §Assumptions]
