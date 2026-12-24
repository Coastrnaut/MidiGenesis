# Recovery Checklist: Recovery counts a record without its line break (MG-4202)

**Purpose**: Judge how well the requirements say what counts, where the search goes on, and what bounds the work
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means that a reader who did not write the specification found the requirement good enough. The author leaves every box open.

## Completeness

- [x] CHK001 - Is every condition under which a record counts named in the requirements, and none only in the assumptions? [Completeness, Spec §FR-001, §FR-004] -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): a record with the length 0 never counts (data-model.md:11, project.cpp:308, the test's case) but the spec did not say so; FR-004 now does, with the header-text rule; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-001 (spec.md:91) and FR-004 (:95) now hold every condition the code asks (src/core/project.cpp:309-324): length above 0, length inside the line, check sum, header line break before the next header text. The assumptions only give reasons.
- [x] CHK002 - Is the place where the search goes on given for a record that counts and for one that does not? [Completeness, Spec §FR-002] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-002 spec.md:92-93 gives both places.
- [x] CHK003 - Are the ways in which a person reaches recovery named, each with a scenario? [Coverage, Spec §US1] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): US1/5 the question at the start (spec.md:53-54), US1/6 the import on the command line (55); research.md D5 names no third way.

## Clarity

- [x] CHK004 - Is it clear which record wins when several count? [Clarity, Spec §FR-003] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-003 spec.md:94: the last one in the file.
- [x] CHK005 - Is the bound of the work a number or a rule that a reader can check, for damaged files too? [Measurability, Spec §FR-005, §SC-003] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-005 (spec.md:96): a fixed multiple of the length for every content; SC-003 (109): 10 seconds for each of two long files.
- [x] CHK006 - Is "the same as before" tied to named cases? [Clarity, Spec §US2, §SC-002] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): US2/1 (spec.md:69-70) lists the damage cases, SC-002 (108) counts them: 5 of 5 and the file without a whole record.

## Consistency

- [x] CHK007 - Do the scenarios, FR-001 and FR-004 use the same rule for a record that counts? [Consistency, Spec §FR-001, §FR-004] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-001 and FR-004 (spec.md:91, 95) are the same rule from both sides, and scenarios 1 to 4 fit it.
- [x] CHK008 - Do story 2 and the success criteria ask for the same time? [Consistency, Spec §US2, §SC-003] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): US2/3 and 4 (spec.md:72-75) and SC-003 (109) all say less than 10 seconds.

## Edge cases

- [x] CHK009 - Is a header text inside a song covered, for a song that counts and for one that does not? [Edge Case, Spec §Edge Cases] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Edge case spec.md:81-82, both cases.
- [x] CHK010 - Are several header texts on one line covered? [Edge Case, Spec §Clarifications] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Clarification spec.md:33 and US2/4 (74-75).
- [x] CHK011 - Is a record with a real line break in its song covered, with a reason? [Edge Case, Spec §Clarifications, §Assumptions] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): Clarification spec.md:31-32 and Assumptions 114-115, each with the reason.

## Scope

- [x] CHK012 - Is it stated that the written file does not change, and which songs are not concerned? [Scope, Spec §FR-006, §Assumptions] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-006 (spec.md:97) and Assumptions 116.
