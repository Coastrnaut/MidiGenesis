# Protection Checklist: A lost or damaged protective setting is never read as permission

**Purpose**: Do the requirements leave a way in which a lost setting still permits something, or in which a healthy installation is disturbed?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The author leaves every box open.

## Requirement Completeness

- [ ] CHK001 Is every setting that protects the person either covered or named as belonging to another feature? [Completeness, Spec §Assumptions]
- [ ] CHK002 Is every way that can cost money named for a lost limit? [Completeness, Spec §FR-004]
- [ ] CHK003 Is it stated for each lost setting how the person puts it right? [Completeness, Spec §FR-002, §FR-005, §FR-006]
- [ ] CHK004 Is the transcript retention after damage specified, so that nothing is deleted by an unsure value? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK005 Is "lost" defined so that two readers judge the same settings alike? [Clarity, Spec §FR-002, §FR-003, §FR-006]
- [ ] CHK006 Is "damaged" explained, and is it said what is not recognised as damage? [Clarity, Spec §Edge Cases]
- [ ] CHK007 Is it clear which requests are free and why they go on? [Clarity, Spec §FR-004, §Clarifications]
- [ ] CHK008 Is the content of every message fixed enough to be judged? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK009 Do "the person is told before the write" and "a background read does not wait for a click" agree? [Consistency, Spec §FR-008, §Clarifications]
- [ ] CHK010 Do the rule for old settings and the rule for a lost mode agree for a mode without a mark? [Consistency, Spec §FR-013, §Edge Cases]
- [ ] CHK011 Is the rule for a stored 0 consistent with the rule for a missing limit? [Consistency, Spec §US2, §FR-003]

## Acceptance Criteria Quality

- [ ] CHK012 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-005]
- [ ] CHK013 Is it required that each repair is shown to fail before it, and is it said what happens with one that does not? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are a new installation, hosts without a mode and complete old settings each covered by a scenario? [Coverage, Spec §US5]
- [ ] CHK015 Is the case without a possible copy specified up to the next start? [Coverage, Spec §US4, §FR-009, §Clarifications]
- [ ] CHK016 Are both stores required, and is it said how the person's own settings stay untouched in tests? [Coverage, Spec §FR-011, §Assumptions]
- [ ] CHK017 Is a missing whole file or registry group named as something that cannot be recognised? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 Are repeated damage and earlier copies specified? [Edge Case, Spec §US4]
- [ ] CHK019 Is the effect on the command line and on the music lanes stated? [Coverage, Spec §FR-012]

## Privacy and Sending

- [ ] CHK020 Is it stated that a refusal sends nothing, repeats nothing and asks no other provider? [Completeness, Spec §FR-007, §Assumptions]
- [ ] CHK021 Is it stated where the copy of the settings stays? [Completeness, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of these boxes and does not change them.
