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

## After the first reading (appended 2026-12-23)

- [ ] CHK022 Is every way in which a settings file can be cut off judged by a requirement, also a cut that leaves only whole lines? [Completeness, Spec §FR-014, §FR-015, §SC-006]
- [ ] CHK023 Is it stated what the record holds, where it lies, who removes a name from it, and what an unreadable record means? [Clarity, Spec §FR-015, §Edge Cases]
- [ ] CHK024 Is a deleted settings file with and without the record covered, and is the choice explained? [Edge Case, Spec §Edge Cases, §Clarifications]
- [ ] CHK025 Is it specified when a person is told of damage met while the studio closes, and how often? [Coverage, Spec §FR-008, §US4, §SC-007]
- [ ] CHK026 Is the case without a copy and without a temporary file specified for sending, saving and telling? [Coverage, Spec §FR-009, §US4]
- [ ] CHK027 Do FR-016 and the Assumptions agree on what this feature does for song backups and what is left to MG-4380? [Consistency, Spec §FR-016, §Assumptions]
- [ ] CHK028 Is it stated what an earlier version of the studio does with the marks, and what that means for this one? [Edge Case, Spec §Edge Cases]
- [ ] CHK029 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of these boxes and does not change them.
