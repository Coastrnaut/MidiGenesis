# Answers Checklist: An AI's new song with only remarks is kept, and a paid answer is never lost

**Purpose**: check the quality of the requirements on refusing, showing, saving and dropping a paid answer, and on privacy
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: A ticked box means that a reviewer found the requirement well written. It says nothing about the code. The boxes stay open
until an independent reader has gone through them.

## Requirement Completeness

- [x] CHK001 Is every reason that may refuse a new song listed? [Completeness, Spec §FR-001] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-001 (error, missing end, can't be built), FR-004
- [x] CHK002 Is it said what the text of a filled drum row must contain? [Completeness, Spec §FR-002] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-002: steps found, steps of a bar, rests added
- [x] CHK003 Are all ways of dropping an answer listed for which the question is required? [Completeness, Spec §FR-009] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-009 lists each way and the ones that don't drop it; FR-017, FR-031 add to it
- [x] CHK004 Is it said for each route where an answer is stored and what the panel says about it? [Completeness, Spec §FR-010, FR-011, FR-012] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Claude API FR-010 and FR-011, Claude Code FR-012; the panel has no third route
- [x] CHK005 Is it said what happens when a save fails? [Completeness, Spec §FR-008] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-008, US2-6, US3-3

## Requirement Clarity

- [x] CHK006 Is the difference between an error and a remark defined? [Clarity, Spec §Key Entities] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Key Entities "Remark"; an error is what the chart reader calls one (Assumptions)
- [x] CHK007 Is "paid" defined, also for a subscription and for a stand-in? [Clarity, Spec §Assumptions, §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Assumptions ("Paid" also for a subscription), the stand-in edge case
- [x] CHK008 Is "new" remark defined for a song that already had remarks? [Clarity, Spec §FR-005] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-005 last sentence, US4-3
- [x] CHK009 Is it clear which choice of the question is the default and what Escape means? [Clarity, Spec §FR-009] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-009 end: go back is the default and Escape
- [x] CHK010 Is it clear which of the two transcript stores is meant? [Clarity, Spec §Clarifications] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:20 (the song's own encrypted store)

## Requirement Consistency

- [x] CHK011 Do the rules for a kept candidate agree between the clarification and the requirement? [Consistency, Spec §Clarifications, §FR-009] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): clarification :21 (not on closing; Cancel asks) agrees with FR-009
- [x] CHK012 Do the storage rules agree with the lead's ruling that nothing is stored by itself on the API route? [Consistency, Spec §FR-010, §FR-011] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-010 (not by itself) and FR-011 (only with transcripts on)
- [x] CHK013 Does the overlap with MG-3939 have a clear border? [Consistency, Spec §Assumptions] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-016 to FR-019 and the Assumptions
- [x] CHK014 Does the changed result for a cut-off song agree with the demand to keep the present outcome codes? [Conflict, Spec §FR-004, §FR-013] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-013: a cut-off song counts as refused, codes as before

## Acceptance Criteria Quality

- [x] CHK015 Can "the whole answer" be measured, on the screen and in the file? [Measurability, Spec §SC-002] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): SC-002 (shown text word for word, file byte for byte)
- [x] CHK016 Can "nothing of its text is stored" be measured? [Measurability, Spec §SC-004] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): SC-004, SC-007
- [x] CHK017 Does every acceptance point of the ledger have scenarios and a planted fault? [Traceability, Spec §Coverage of the ledger's acceptance] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the table "Coverage of the ledger's acceptance": each AC has scenarios and a planted fault

## Scenario and Edge Case Coverage

- [x] CHK018 Is a refused Apply after a good answer covered? [Coverage, Spec §US2] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US2-4, US3-14, FR-031
- [x] CHK019 Is an answer that came only in part covered? [Edge Case, Spec §FR-007] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-007, FR-033 and the edge cases on a partial answer
- [x] CHK020 Is a request that still runs while the person closes covered? [Edge Case, Spec §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US3-8, FR-026 and the edge case of a running request
- [x] CHK021 Is an applied new song whose folder can't be made covered? [Edge Case, Spec §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the edge case of an applied song whose folder can't be written, FR-028
- [x] CHK022 Are failures of the encryption covered? [Edge Case, Spec §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the edge case on encryption, FR-011 last sentence

## Non-Functional Requirements

- [x] CHK023 Are the rules for secrets, expiry, deletion and the portable archive named for the encrypted copy? [Privacy, Spec §FR-011] -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-011 said only "left out of the portable archive"; a protected archive keeps the transcripts encrypted (privacy-security.md:380-381, :636-637); repaired as the lead decided; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): FR-011 agrees with privacy-security.md:380-383 and :635-640 on redaction, encryption, expiry and deletion
- [x] CHK024 Are keyboard and screen reader requirements given for the new controls? [Accessibility, Spec §FR-015] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-015
- [x] CHK025 Is it excluded that any of this sends a request? [Cost, Spec §FR-013] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-013 first sentence, US2-5
- [x] CHK026 - Which public page names this behaviour, and does it change with this feature? [Completeness, Gap] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-015 names ai-composer.md and privacy-security.md; ai-composer.md:208-245 and privacy-security.md:165-227 say it

## Notes

- `/speckit-implement` reads the boxes but doesn't change them.
