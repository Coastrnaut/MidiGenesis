# Consent Text Checklist: The consent says where answers are stored (MG-4398)

**Purpose**: is the added sentence specified so that it is true, complete and understood by a person who reads it once?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [x] CHK001 Are the exact words given, with its place in the text and how often it appears? [Completeness, Spec §FR-001] -> right, reader QQ at 0d91772b89 (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): spec.md:14-15, :91 "exactly once, at its end"; contracts/consent-text.md:12-13; cli_studio_route.h:162-164
- [x] CHK002 Is every action named for which the sentence has to be true? [Completeness, Spec §FR-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-003 names AI verbs and a new song with AI.)
- [x] CHK003 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-007, §Assumptions] (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: The page is named and changes (docs/guides/privacy-security.md:180, 202, 228-246), but its sentence "The answers are kept in your Windows user account, not in the song" is not true of the chart part: the chart text of a) -> wrong, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): guide "What the song itself holds" left out a changed whole song; guide:306 repaired (names **Change the whole song**); open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): privacy-security.md:300-309 separates chart after Apply, brief of a Write draft, changed section or whole song as candidate before Apply
- [x] CHK004 Is it specified what a refusal starts, sends and stores? [Completeness, Spec §FR-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-005.)

## Requirement Clarity

- [x] CHK005 Can a person without technical knowledge understand "its own data folder" and "readable text"? [Clarity, Spec §FR-001, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK006 Is it clear which cases "delete the song" covers? [Clarity, Spec §FR-003, §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-003, clarification 2.)
- [x] CHK007 Is it clear who approved the wording, and what happens if a part of it is untrue? [Clarity, Spec §Input] -> right, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): spec.md:12 (the owner, 2026-12-23, via the lead), :17-19, :21

## Requirement Consistency

- [x] CHK008 Is the change against the ledger row explained and decided by someone who may decide it? [Consistency, Spec §Input] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK009 Do "only this sentence is added" and "an old consent asks again" fit together? [Consistency, Spec §FR-002, §FR-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK010 Do the sentence and the guide have to say the same thing? [Consistency, Spec §FR-007] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-007 demands it (what both say is judged at CHK003 and CHK014).)

## Acceptance Criteria Quality

- [x] CHK011 Can each part of the approved words be measured? [Measurability, Spec §SC-002, §SC-003] -> right, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): SC-002 (:114), SC-003 (:116), before the person accepts: US2 AC5, AC6 (:73-75)
- [x] CHK012 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..009] -> wrong, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): FR-006 (sent text, limits), FR-002 and FR-008 had no criterion in the spec; SC-005 added in QQ's words; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): SC-005 counts FR-002, FR-006 and FR-008 (the "no provider" half of FR-008 is counted in MG-4374 SC-004)

## Scenario and Edge Case Coverage

- [x] CHK013 Are an answer that could not be stored and an answer that the person deletes covered? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge cases 2 and 3.)
- [x] CHK014 Is it stated which parts of an answer the song holds, and which of them before the person accepts them? [Coverage, Spec §Edge Cases] -> wrong, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): the list left out a changed whole song, kept as a candidate before Apply (ai_verb_panel.cpp:55, :744; verb_reply.cpp:561); spec.md:32 repaired; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): spec.md:31-33, :79-80 and FR-009 limit the encrypted copy to the API; MG-4260 FR-021: Claude Code keeps none in the song
- [x] CHK015 Is the boundary to song batches stated? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Dependencies and Assumptions

- [x] CHK016 Is the order with MG-4374 stated, and why? [Dependency, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK017 Is it stated that everyone is asked once more for each song? [Assumption, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
