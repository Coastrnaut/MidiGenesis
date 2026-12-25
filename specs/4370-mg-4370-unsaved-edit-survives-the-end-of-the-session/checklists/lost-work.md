# Lost Work Requirements Checklist: An edit that could not be saved survives the end of the session

**Purpose**: Are the requirements on kept edits, the record of the close and the offer complete, clear and consistent?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: A box belongs to the reader who did not write the spec. `[x]` means that the requirement is well written, not that the code is done.

## Requirement Completeness

- [x] CHK001 Is it said for each way a session can end (Windows' signal, crash, normal close, cancelled log-off) what happens to unsaved edits? [Completeness, Spec §FR-001, FR-002, Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Windows' signal spec.md:165-167, crash 163-164 and 77-80, normal close 136-139, cancelled log-off 143-144.
- [x] CHK002 Is every case listed in which a kept edit may be deleted, and are all others excluded? [Completeness, Spec §FR-010] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:184-185 lists the four cases with "only" and says a failed or refused choice leaves the file; the silent removal at spec.md:146-147 is the case "its music is stored".
- [x] CHK003 Is it said where the edit is kept when the song's folder can't be written, and what follows when no place can? [Completeness, Spec §FR-004, FR-005] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:170-174: the studio's own data folder, and when nothing takes it the close is not normal and the reason is named.
- [x] CHK004 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-013] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:188-190 names three pages, and they say it: docs/guides/professional.md:180-184 and 220-231, troubleshooting.md:58-60, privacy-security.md:168.

## Requirement Clarity

- [x] CHK005 Is "unsaved edits" defined, with its border to edits that wait for their first save? [Clarity, Spec §Background] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:20-21.
- [x] CHK006 Is it unambiguous when a close counts as normal? [Clarity, Spec §FR-005, Clarifications] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:172-174 and 27-28 give the same rule (nothing unsaved, or all refused and kept).
- [x] CHK007 Is the time until an edit is kept given as a number? [Clarity, Spec §FR-001, SC-003] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:163-164 and 214: one second.
- [x] CHK008 Is the effect of each of the four choices stated, with the default and the effect of Escape? [Clarity, Spec §FR-008] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:178-180 names the choices, the default and Escape; the effects stand at spec.md:95-105.

## Requirement Consistency

- [x] CHK009 Do the rule for the normal close and the story of the failed save say the same? [Consistency, Spec §US1, FR-005] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:59-60 and 173-174 both say: not normal after a failed save, although the edit is kept.
- [ ] CHK010 Do the borders to MG-4259, MG-4355 and MG-4356 leave no overlap and no gap? [Consistency, Spec §Assumptions] -> undecidable, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): the borders are stated (spec.md:223-228), but MG-4259, MG-4355 and MG-4356 have no spec folder here, so the other side cannot be checked -> undecidable, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): The borders are stated (spec.md:228-233), but MG-4259, MG-4355 and MG-4356 have no spec folder in the reading copy, so the other side can't be read. (gate 4c review 2026-12-25: open, MG-4259, MG-4355 and MG-4356 still have no spec folder on main, so the other side of each border can't be read)
- [x] CHK011 Is the read-only case the same in the story, the edge cases and the requirements? [Consistency, Spec §US4, FR-011] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:123-124, 153-154 and 186 agree (no offer, no change, no deletion).

## Scenario and Edge Case Coverage

- [x] CHK012 Is it stated what happens to a newer version of the song when edits are put back? [Coverage, Spec §FR-009] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:181-183: a new branch from the old version; no stored version is changed.
- [x] CHK013 Are a damaged kept edit, a kept edit of another song and several kept edits covered? [Edge Case, Spec §Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:148-150.
- [x] CHK014 Is the end between "stored" and "kept edit removed" covered? [Edge Case, Spec §Edge Cases] -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): after "Put them back" on a new branch the edge case did not hold (document.cpp:1939-1945 compares the edit's own branch only); the case is now named: offered once more, nothing lost (lead 2026-12-23); open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Two edge cases cover it: stored on the shown branch (:148-149, removed without an offer) and stored on a new branch (:151-152, offered once more, nothing lost). Both agree with FR-010 (deleted only when its music is stored).
- [x] CHK015 Is it stated for every way of opening a song whether the offer comes? [Coverage, Spec §FR-006, US4] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:175-177 (every opening that can write), 186 (read-only: none), 154 (damaged: none), 155 (classic project: none).
- [x] CHK016 Is it stated what a window that asks no questions does? [Coverage, Spec §FR-006] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:176-177: names them in the status bar and leaves them.

## Acceptance Criteria Quality

- [x] CHK017 Can each success criterion be counted, and does each ledger acceptance have at least one? [Measurability, Spec §SC-001 to SC-007] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): SC-001 to SC-007 are counts; AC-1 has SC-001 and SC-003, AC-2 SC-002, SC-004 and SC-006, AC-3 SC-005 (spec.md:210-217).
- [x] CHK018 Is each planted fault tied to one requirement? [Measurability, Spec §SC-007] -> wrong, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): the planted faults were tied to tests only; quickstart.md's table now has a column "Rule"; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): quickstart.md's table has a column \"Rule\" with one or two requirements for each of the eight patches; the four faults of SC-007 are among them (FR-002/005, FR-006, FR-009, FR-010).

## Non-Functional Requirements

- [x] CHK019 Is it stated what a kept edit must not hold, and that nothing is sent? [Privacy, Spec §FR-003, FR-012] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:168-169 (no file path, key, credential or AI request) and 187.
- [x] CHK020 Are the known limits (the first half second, the first second after a refusal) stated as limits? [Assumption, Spec §Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:156-157, both marked "Known limit".

## Notes

- `/speckit-implement` reads the state of these boxes and doesn't change it.
