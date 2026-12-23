# Approval Text Checklist: The approval of a batch names what a restart costs (MG-4397)

**Purpose**: is it specified so that the text is true for each case, seen before the approval, and changes nothing that was approved?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [x] CHK001 Is the exact text given once, and every place where it stands? [Completeness, Spec §FR-001, §FR-002, §FR-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Text in the spec and the contract; contract lists the places.)
- [x] CHK002 Are the finished, held, refused, failed, uncertain and not tried songs all covered? [Completeness, Spec §FR-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: docs/cli/README.md:747-752, docs/guides/ai-composer.md:1711-1712, docs/guides/privacy-security.md:250-254. All true of the code.)
- [x] CHK004 Are the outputs named that other programs read and that stay as they are? [Completeness, Spec §FR-008] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-008.)

## Requirement Clarity

- [x] CHK005 Can a person tell "start again", "rerun" and "a new plan" apart after reading the text once? [Clarity, Spec §FR-001] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK006 Is "tried" explained against "sent"? [Clarity, Spec §Clarifications] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Clarification 1.)
- [x] CHK007 Is it clear how long the approval holds, or where that stands? [Clarity, Spec §Clarifications] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Clarification 3 (24 hours unless set; the guide gives it) and edge cases 3 and 4.)

## Requirement Consistency

- [x] CHK008 Is the difference to the ledger row explained and confirmed? [Consistency, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK009 Do "nothing is resent is gone" and "what is sent does not change" fit together? [Consistency, Spec §FR-004, §FR-007] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK010 Is a changed approval text consistent with approvals that stay valid? [Consistency, Spec §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-006; the older rule about a new program is named.)

## Acceptance Criteria Quality

- [x] CHK011 Can each case be counted in songs sent? [Measurability, Spec §SC-002] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK012 Can "keeps every byte" be measured? [Measurability, Spec §SC-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK013 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..010] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Scenario and Edge Case Coverage

- [x] CHK014 Are the continuation of a cut-off answer and the wait for a new usage period told apart from a restart? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK015 Are an expired approval and a song stopped by the safety check covered? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK016 Is it stated what "cost again" means where nothing costs money? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Last edge case.)

## Dependencies and Assumptions

- [x] CHK017 Is it stated that batches that are running are not disturbed? [Assumption, Spec §User Story 3] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: US3 and edge case 4.)
