# Consent Text Checklist: The consent says where answers are stored (MG-4398)

**Purpose**: is the added sentence specified so that it is true, complete and understood by a person who reads it once?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [x] CHK001 Is the exact sentence given, with its place in the text and how often it appears? [Completeness, Spec §FR-001] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK002 Is every action named for which the sentence has to be true? [Completeness, Spec §FR-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-003 names AI verbs and a new song with AI.)
- [ ] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-007, §Assumptions] (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: The page is named and changes (docs/guides/privacy-security.md:180, 202, 228-246), but its sentence "The answers are kept in your Windows user account, not in the song" is not true of the chart part: the chart text of a)
- [x] CHK004 Is it specified what a refusal starts, sends and stores? [Completeness, Spec §FR-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-005.)

## Requirement Clarity

- [x] CHK005 Can a person without technical knowledge understand "its own data folder" and "readable text"? [Clarity, Spec §FR-001, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK006 Is it clear which cases "delete the song" covers? [Clarity, Spec §FR-003, §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-003, clarification 2.)
- [x] CHK007 Is it clear who approved the wording, and what happens if a half of it is untrue? [Clarity, Spec §Input] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Input: approved by the owner; if a half is untrue, the work stops and the lead is told. That case is here.)

## Requirement Consistency

- [x] CHK008 Is the change against the ledger row explained and decided by someone who may decide it? [Consistency, Spec §Input] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK009 Do "only this sentence is added" and "an old consent asks again" fit together? [Consistency, Spec §FR-002, §FR-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK010 Do the sentence and the guide have to say the same thing? [Consistency, Spec §FR-007] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-007 demands it (what both say is judged at CHK003 and CHK014).)

## Acceptance Criteria Quality

- [ ] CHK011 Can both halves of the sentence be counted with files? [Measurability, Spec §SC-002, §SC-003] (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: SC-002 counts "0 files with its text in the song's folder". The test puts its marker before BEGIN CHART (tests/gui/test_verb_reply_kept.cpp:334), so it cannot see the chart text in the song. Repair: put a second marker i)
- [x] CHK012 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..008] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Scenario and Edge Case Coverage

- [x] CHK013 Are an answer that could not be stored and an answer that the person deletes covered? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge cases 2 and 3.)
- [ ] CHK014 Is it stated that accepted music is in the song although the answer's text isn't? [Coverage, Spec §Edge Cases] (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge case 1 says "The notes are then in the song; the text of the answer isn't." Not true: the chart text is. Repair: "the notes and the song text of the answer are then in the song; the rest of the answer isn't", after)
- [x] CHK015 Is the boundary to song batches stated? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Dependencies and Assumptions

- [x] CHK016 Is the order with MG-4374 stated, and why? [Dependency, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK017 Is it stated that everyone is asked once more for each song? [Assumption, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
