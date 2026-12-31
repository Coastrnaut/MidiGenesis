# Rights Checklist: Applying a plan keeps the song's rights and AI mark

**Purpose**: Check whether the requirements say completely and clearly which entries stay, and on which ways
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that an independent reader found the requirement well written. It does not mean that the work is done. The writer ticks nothing.

## Requirement Completeness and Clarity

- [ ] CHK001 Are all ways named in which a plan becomes a version of a song? [Completeness, Spec §FR-002]
- [ ] CHK002 Is each of the three entries described so that a person knows where it comes from? [Clarity, Spec §The fault, §Key Entities]
- [ ] CHK003 Is it specified that the entries stay when all the music is new, and why? [Clarity, Spec §Clarifications]
- [ ] CHK004 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-006]

## Consistency

- [ ] CHK005 Does the rule agree with what MG-4036 decided about the import note? [Consistency, Spec §Assumptions]
- [ ] CHK006 Is it clear what an export carries before and after MG-4332 is built? [Consistency, Spec §Assumptions, §US2]

## Scenario and Edge Case Coverage

- [ ] CHK007 Are songs with and without a lock, and a plan with another tempo, covered? [Coverage, Spec §US1, §Edge Cases]
- [ ] CHK008 Is it specified what happens to an entry that can't be read? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 Is it specified that nothing of the entries is sent to an AI? [Privacy, Spec §FR-004]

## Dependencies and Acceptance Criteria

- [ ] CHK010 Is the reason convincing that neither MG-4320 nor MG-4332 has to come first? [Dependency, Spec §Assumptions]
- [ ] CHK011 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-003]
