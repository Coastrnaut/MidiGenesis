# History Check Checklist: validate, health and the write guard report damage in the history graph

**Purpose**: Requirements quality for MG-4050
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all three places (validate, health, the write guard) given a requirement? [Completeness, Spec §FR-001..003] (met: Met: FR-001 validate, FR-002 health, FR-003 guard.)
- [x] CHK002 - Are the writing commands that get the guard named or bounded? [Completeness, Spec §FR-003, Contract] (met: Met: FR-003 says every command that rechecks integrity today; the contract lists them.)
- [x] CHK003 - Are the ways to get the music out listed concretely (read-only, export, backup restore) with where to run them? [Completeness, Spec §FR-004] (met: Met: FR-004 lists read-only opening, export of an intact version and restore into a new folder, with the command and the studio menu.)

## Requirement Clarity

- [x] CHK004 - Is the problem line's form (`history: <code> <subject>: <detail>`) defined? [Clarity, Spec §FR-001] (met: Met: FR-001 gives the form; data-model repeats it.)
- [x] CHK005 - Is the rule for a remark (not damage) defined, with the source of its list? [Clarity, Spec §FR-005, Clarifications] (met: Met: FR-005 and clarification 3: a remark is a finding the survey records on healthy songs; the list lives in research.md R1.)
- [x] CHK006 - Is it said whether the guard uses the full or the cheap check? [Clarity, Clarifications] (met: Met: clarification 1 and R2: the full check.)

## Requirement Consistency

- [x] CHK007 - Do the exit values agree across validate (5), health (5) and the existing guard refusal? [Consistency, Spec §FR-001, §FR-002, Contract] (met: Met: validate 5, health 5 (clarification 2), the guard keeps its refusal exit (contract).)
- [x] CHK008 - Is "nothing changes for clean songs" consistent with the survey requirement? [Consistency, Spec §FR-005, §FR-007] (met: Met: FR-007 and FR-005 both keep healthy songs unaffected; SC-002 measures it.)

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..004 measurable (counts and a byte comparison)? [Measurability, Spec §SC] (met: Met: SC-001 2/2 and 1/1, SC-002 0 refused, SC-003 byte-identical, SC-004 a test per scenario.)
- [x] CHK010 - Is the planted fault named for the tests? [Acceptance Criteria, Spec §SC-004] (met: Met: SC-004 names "the history check is not called"; quickstart lists one per test.)

## Scenario and Edge Case Coverage

- [x] CHK011 - Are read-only commands required to keep working on a damaged song? [Coverage, Spec §FR-006, §US2.2] (met: Met: FR-006 and US2 scenario 2.)
- [x] CHK012 - Are unreadable history, several findings, a held song and a long history covered? [Edge Case, Spec §Edge Cases] (met: Met: Edge Cases list the four.)
- [x] CHK013 - Is the survey's input set defined (fixtures, old formats, flow songs)? [Coverage, Spec §FR-005, Research R1] (met: Met: FR-005 names the inputs; R1 lists them.)

## Non-Functional

- [x] CHK014 - Is it required that the checks never write, repair or delete? [Non-Functional, Spec §FR-008, §SC-003] (met: Met: FR-008, SC-003.)
- [x] CHK015 - Is the cost of the full check in the guard addressed (once per command, time recorded)? [Performance, Spec §Edge Cases, Research R2] (met: Met: Edge Cases (once per writing command) and R2/R1 (time recorded).)

## Dependencies & Assumptions

- [x] CHK016 - Are the neighbouring ids (MG-4049 studio guard, MG-4114, MG-564 G3, MG-2782) placed out of scope? [Assumption, Spec §Assumptions] (met: Met: Assumptions name all four.)
- [x] CHK017 - Which public page names this behaviour, and does it change with this feature? [Docs, Gap] (docs/cli/README.md: the validate and health rows of both tables and the health section; they change with this feature) -> right on second look, reader GG item 27 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: docs/cli/README.md:3233, :3247, :4511, :4615-4640 (reopened: reader II at 90b2e863e0 (C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md): the README said backup checks the whole history and did not say the history check runs at opening for writing; both corrected with II's text; open for a second look) -> reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right on second look at cf0460ec29 (bfb0258869) -> reopened: wrong (small) on reader GG round 2 at 96d06b42c9, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md; the lead took GG's sentence, checked at the named place; open for a second look (README:4726 and the MG-4113 bullet in GG's words, sqlite_store.cpp:2362-2380) -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): docs/cli/README.md:3402, :3416, :4807, :4920-4922 and :4931-4943 agree with FR-001 to FR-003
