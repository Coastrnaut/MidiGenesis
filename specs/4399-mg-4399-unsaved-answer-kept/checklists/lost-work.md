# Lost Work Checklist: An unsaved AI answer is tried again and never lost without a question (MG-4399)

**Purpose**: Unit tests for the requirements' wording: what is unsaved, when it is tried again, what the closing asks, what stays as it is
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: These items test the written requirements. `[x]` means that an independent reader found the item met; the agent that wrote the
feature leaves every box open.

## Requirement Completeness

- [x] CHK001 - Is "unsaved answer" defined so that two readers count the same changes? [Completeness, Spec §Key Entities, data-model.md] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Key Entities (from an AI connection, waiting, would not be listed after reopening)
- [x] CHK002 - Is every moment named at which the answer is tried again, and every moment at which it isn't? [Completeness, Spec §FR-001, §Assumptions] -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): a new session also tries once more to store the answer (plan.md:31, composer_session.cpp mayReplaceSession); FR-006 now says it; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): every save (FR-001), close (FR-004), new start (FR-006), back on the branch, log-off named; composer_session.cpp:239-251 and mainwindow.cpp:3565-3566 fit, except the log-off that MG-4441 builds
- [x] CHK003 - Are both ways out of the closing question stated with what they keep and lose? [Completeness, Spec §FR-004, §US2] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US2-1 and US2-2, FR-004
- [x] CHK004 - Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-010] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-010; docs/guides/ai-composer.md:82-88 says when it is tried again and that closing asks first

## Requirement Clarity

- [x] CHK005 - Is "a save of the song" defined without room for "only some saves"? [Clarity, Spec §Assumptions] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Assumptions: "Every save" is every moment the save state becomes "saved"
- [x] CHK006 - Is it clear on which version the answer is stored after an edit, and what an approval does then? [Clarity, Spec §FR-002, §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-002 and the edge case of an outdated approval
- [x] CHK007 - Are the question's title, buttons, default and Escape given word for word? [Clarity, contracts/unsaved-answer.md] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): contracts/unsaved-answer.md:15-24, word for word as mainwindow.cpp:3534-3578

## Requirement Consistency

- [x] CHK008 - Does the closing question agree with that of the other AI windows, and is the one difference (no file) explained? [Consistency, Spec §FR-005, §Assumptions] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-005 has the words of MG-4260's contract; the missing "save as a file" is explained in the Assumptions
- [x] CHK009 - Do FR-006 (a start is refused) and the edge case "a song without a song folder" agree? [Consistency, Spec §FR-006, §Edge Cases] -> right before the repair, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-006 agreed with the edge cases; both changed with the lead's decision of 2026-12-23 (no replacement without a question, also without a folder; MG-4441); open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): FR-006 and the edge cases both ask first without a song folder; stronger than the old text
- [x] CHK010 - Does the feature leave MG-4103's rules (stop sending, listed for approval) unchanged? [Consistency, Spec §FR-009] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-009, the edge case on another branch; MG-4103 FR-007 was updated to match

## Scenario and Edge Case Coverage

- [x] CHK011 - Are the cases another branch, read-only song, no song folder and offline session each given an outcome? [Coverage, Spec §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:111-118
- [x] CHK012 - Is the order given when both the answer and the song can't be saved? [Coverage, Spec §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:130
- [x] CHK013 - Is a run still under way at the close covered? [Coverage, Spec §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:119-125, US2-5 to US2-7
- [x] CHK014 - Is an answer that brought no change covered? [Coverage, Spec §FR-008] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-008 and its edge case
- [x] CHK015 - Is opening another song in the same window named as inside or outside the scope? [Coverage, Spec §Assumptions] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Assumptions: opening another song keeps today's behaviour, MG-4349 asks about the song

## Acceptance Criteria Quality

- [x] CHK016 - Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): SC-001 to SC-004 are counts
- [x] CHK017 - Does every functional requirement have a scenario or a planted fault? [Traceability, quickstart.md] -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-010 had no scenario, criterion or plant; SC-005 added; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): SC-005 measures FR-010; ai-composer.md:82-90 names both questions

## Non-Functional Requirements

- [x] CHK018 - Is it stated that nothing is sent or paid by a retry, the question or a refused start? [Privacy and cost, Spec §FR-007, §SC-003] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-007 and SC-003
- [x] CHK019 - Is the waiting time of a try with a locked file limited in the plan? [Performance, plan.md §Constraints] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): plan.md:31: 5 seconds, only after a save, at the close or at a start
- [x] CHK020 - Can the question be read and answered with the keyboard alone? [Accessibility, contracts/unsaved-answer.md] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the contract gives default button, Escape and both labels

## Dependencies

- [x] CHK021 - Are MG-4103, MG-3939, MG-4260 and MG-4349 named with what each one owns? [Dependency, Spec §Assumptions] -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): MG-3939 stood only in brackets; the Assumptions say what it owns (and that MG-4441 owns the question without a folder); open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): spec.md names 4103, 3939, 4260, 4349 and 4441 with what each owns
