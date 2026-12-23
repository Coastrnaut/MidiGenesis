# Approval Text Checklist: The approval of a batch names what a restart costs (MG-4397)

**Purpose**: is it specified so that the text is true for each case, seen before the approval, and changes nothing that was approved?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Is the exact text given once, and every place where it stands? [Completeness, Spec §FR-001, §FR-002, §FR-003]
- [ ] CHK002 Are the finished, held, refused, failed, uncertain and not tried songs all covered? [Completeness, Spec §FR-005]
- [ ] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009, §Assumptions]
- [ ] CHK004 Are the outputs named that other programs read and that stay as they are? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 Can a person tell "start again", "rerun" and "a new plan" apart after reading the text once? [Clarity, Spec §FR-001]
- [ ] CHK006 Is "tried" explained against "sent"? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is it clear how long the approval holds, or where that stands? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 Is the difference to the ledger row explained and confirmed? [Consistency, Spec §Assumptions]
- [ ] CHK009 Do "nothing is resent is gone" and "what is sent does not change" fit together? [Consistency, Spec §FR-004, §FR-007]
- [ ] CHK010 Is a changed approval text consistent with approvals that stay valid? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK011 Can each case be counted in songs sent? [Measurability, Spec §SC-002]
- [ ] CHK012 Can "keeps every byte" be measured? [Measurability, Spec §SC-003]
- [ ] CHK013 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..010]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are the continuation of a cut-off answer and the wait for a new usage period told apart from a restart? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Are an expired approval and a song stopped by the safety check covered? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Is it stated what "cost again" means where nothing costs money? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK017 Is it stated that batches that are running are not disturbed? [Assumption, Spec §User Story 3]
