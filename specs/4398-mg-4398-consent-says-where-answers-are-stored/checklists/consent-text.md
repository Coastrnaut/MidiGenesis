# Consent Text Checklist: The consent says where answers are stored (MG-4398)

**Purpose**: is the added sentence specified so that it is true, complete and understood by a person who reads it once?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Are the exact words given, with its place in the text and how often it appears? [Completeness, Spec §FR-001]
- [ ] CHK002 Is every action named for which the sentence has to be true? [Completeness, Spec §FR-003]
- [ ] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-007, §Assumptions]
- [ ] CHK004 Is it specified what a refusal starts, sends and stores? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 Can a person without technical knowledge understand "its own data folder" and "readable text"? [Clarity, Spec §FR-001, §Assumptions]
- [ ] CHK006 Is it clear which cases "delete the song" covers? [Clarity, Spec §FR-003, §Edge Cases]
- [ ] CHK007 Is it clear who approved the wording, and what happens if a part of it is untrue? [Clarity, Spec §Input]

## Requirement Consistency

- [ ] CHK008 Is the change against the ledger row explained and decided by someone who may decide it? [Consistency, Spec §Input]
- [ ] CHK009 Do "only this sentence is added" and "an old consent asks again" fit together? [Consistency, Spec §FR-002, §FR-004]
- [ ] CHK010 Do the sentence and the guide have to say the same thing? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK011 Can each part of the approved words be measured? [Measurability, Spec §SC-002, §SC-003]
- [ ] CHK012 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..008]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are an answer that could not be stored and an answer that the person deletes covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is it stated which parts of an answer the song holds, and which of them before the person accepts them? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is the boundary to song batches stated? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK016 Is the order with MG-4374 stated, and why? [Dependency, Spec §Assumptions]
- [ ] CHK017 Is it stated that everyone is asked once more for each song? [Assumption, Spec §Assumptions]
