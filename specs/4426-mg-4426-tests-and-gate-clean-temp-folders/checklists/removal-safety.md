# Removal Safety Checklist: Tests and the gate clean up their temporary folders

**Purpose**: Are the requirements on what is never removed complete, clear and testable?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written, not that it is built. Boxes stay open for a reader
who did not write the spec.

## Requirement Completeness

- [x] CHK001 Are all kinds of folders that must never be removed listed: in use, child still running, another program, no note? [Completeness, Spec §FR-004, §FR-005] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:145), FR-005 (spec.md:147)
- [x] CHK002 Is it said what happens to a folder that looks like a run folder but has no owner note? [Completeness, Spec §FR-005, Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (spec.md:147) and edge spec.md:133: never removed
- [x] CHK003 Are the folders outside the temporary folder that a test makes (Qt settings) covered, with the rule that says whose they are? [Completeness, Spec §FR-009] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-009 (spec.md:154): only folders with the unique name of that run
- [x] CHK004 Is there a way to switch each removal off, and is it named for tests and for the gate? [Completeness, Spec §FR-007, §FR-014] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): the removal of the comparison tests' old side (FR-015, "in every case") has no switch and the spec did not say so; FR-015 now says "also with MG_KEEP_TEMP=1"; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-007 (test programs), FR-014 (gate, three switches named) and FR-015 (:166), which says that the old side goes "also with MG_KEEP_TEMP=1", so the one removal without a switch is named.
- [x] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-016] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-016 (spec.md:167), spec.md:195; docs/guides/build.md:629-634 says it

## Requirement Clarity

- [x] CHK006 Is "left-over" defined so that two readers would sort the same folder the same way? [Clarity, Spec §FR-005] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (spec.md:147): name form plus owner note
- [x] CHK007 Is "still used" explained for a run that was killed while a program it started goes on? [Clarity, Spec §FR-004, Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:145) and spec.md:35-37
- [x] CHK008 Is the limit for the folder of an earlier gate given as a number and from which moment it counts? [Clarity, Spec §FR-012] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-012 (spec.md:159): an hour, from the last use

## Requirement Consistency

- [x] CHK009 Do "removed after a failure" for tests and "kept after a failure" for the gate stand side by side with a reason for each? [Consistency, Spec §FR-002, §FR-011] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (spec.md:141) with spec.md:29, FR-011 (spec.md:158) with :33
- [x] CHK010 Does the 24 hour rule of the gate agree with "only its own left-overs", or is the exception stated? [Consistency, Spec §FR-013, Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-013 (spec.md:161) and spec.md:38-39
- [x] CHK011 Does the changed meaning of the older check for left folders agree with its own requirements? [Consistency, Assumptions] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): MG-1199 FR-008/SC-004 say the extended check has 1 subject, T011 adds four, and runner leftovers are removed, not reported (MG-1199 FR-005); the extended list really has 5 (MidiGenesisParamTests.cmake:75-76), so MG-1199 got amendments/001.md (lead 2026-12-23) and the Assumption names it; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): The assumption (:194-196) says what changes in MG-1199, and MG-1199 amendments/001.md changes FR-008, SC-004 (5 subjects, named) and FR-005 in the same words.

## Scenario and Edge Case Coverage

- [x] CHK012 Are two runs of the same program at the same moment covered? [Coverage, Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edge spec.md:130
- [x] CHK013 Is the reuse of a process number covered? [Coverage, Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edge spec.md:131
- [x] CHK014 Is it said that a removal that fails changes no test result? [Coverage, Spec §FR-008] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-008 (spec.md:152)
- [x] CHK015 Is the gap between two steps of a gate workflow covered, when no process holds the folder? [Coverage, Spec §FR-012] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-012 (spec.md:159): a folder counts by last use, one hour, so the gap between steps is covered

## Acceptance Criteria Quality

- [x] CHK016 Does every rule that keeps a folder have a planted folder that would go without the rule? [Measurability, Spec §SC-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): SC-003 (spec.md:182)
- [x] CHK017 Can "no single test had to be changed" be read off the change itself? [Measurability, Spec §SC-005] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): SC-005 (spec.md:185): read off the list of changed files

## Dependencies & Assumptions

- [ ] CHK018 Is the assumption that all registered C++ tests use the shared start checked against the build files? [Assumption] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): the Assumption that all C++ tests share the start was unchecked and wrong (tests/evidence/CMakeLists.txt:580-585 register tests with their own main); now names the exception tests/evidence (lead); open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 229): repaired with its sentence; open until a reader has seen the repair
- [x] CHK019 Is it said what happens to the folders made before this feature? [Assumption] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): assumption spec.md:191-192

