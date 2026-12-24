# Recovery Checklist: Recovery counts a record without its line break (MG-4202)

**Purpose**: Judge how well the requirements say what counts, where the search goes on, and what bounds the work
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means that a reader who did not write the specification found the requirement good enough. The author leaves every box open.

## Completeness

- [ ] CHK001 - Is every condition under which a record counts named in the requirements, and none only in the assumptions? [Completeness, Spec §FR-001, §FR-004] -> wrong, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): a record with the length 0 never counts (data-model.md:11, project.cpp:308, the test's case) but the spec did not say so; FR-004 now does, with the header-text rule; open for a second look
- [ ] CHK002 - Is the place where the search goes on given for a record that counts and for one that does not? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the ways in which a person reaches recovery named, each with a scenario? [Coverage, Spec §US1]

## Clarity

- [ ] CHK004 - Is it clear which record wins when several count? [Clarity, Spec §FR-003]
- [ ] CHK005 - Is the bound of the work a number or a rule that a reader can check, for damaged files too? [Measurability, Spec §FR-005, §SC-003]
- [ ] CHK006 - Is "the same as before" tied to named cases? [Clarity, Spec §US2, §SC-002]

## Consistency

- [ ] CHK007 - Do the scenarios, FR-001 and FR-004 use the same rule for a record that counts? [Consistency, Spec §FR-001, §FR-004]
- [ ] CHK008 - Do story 2 and the success criteria ask for the same time? [Consistency, Spec §US2, §SC-003]

## Edge cases

- [ ] CHK009 - Is a header text inside a song covered, for a song that counts and for one that does not? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Are several header texts on one line covered? [Edge Case, Spec §Clarifications]
- [ ] CHK011 - Is a record with a real line break in its song covered, with a reason? [Edge Case, Spec §Clarifications, §Assumptions]

## Scope

- [ ] CHK012 - Is it stated that the written file does not change, and which songs are not concerned? [Scope, Spec §FR-006, §Assumptions]
