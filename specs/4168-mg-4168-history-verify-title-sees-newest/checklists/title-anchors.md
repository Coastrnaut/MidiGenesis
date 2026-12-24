# Verification Integrity Checklist: history verify --title never leaves out a broken newest revision

**Purpose**: Unit tests for the requirements of MG-4168 (which revisions a title check covers, how broken ones are
named, byte identity, prov refusal, unsafe titles, tests)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means an independent reviewer judged the requirement written well enough; it says nothing about the code. Every
box is left open for that reader (lead rule).

## Requirement Completeness

- [x] CHK001 Does the spec name every title file and field whose revision is checked (pointer revision, pointer prior, trusted revision)? [Completeness, Spec §FR-001] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-001 spec.md:102-103 names `revision` and `prior` of the pointer and `revision` of the trusted file.
- [x] CHK002 Are the problem codes listed for every way a named revision can be wrong (missing, broken, other title, title file not JSON)? [Completeness, Spec §FR-002..FR-005] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-002 `anchor_missing`, FR-003 `anchor`, FR-004 `title_mismatch`, FR-005 `anchor_unreadable` (spec.md:104-113).
- [x] CHK003 Does each problem's detail name the file and field that names the revision? [Completeness, Spec §FR-002..FR-004] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:105-111 give the words "named by <file> <field>" for all three.
- [x] CHK004 Is the prov refusal specified for every case of FR-002..FR-005, including that no output file is written? [Completeness, Spec §FR-006] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-006 spec.md:114-115: exit 5 for FR-002 to FR-005 and no output file.
- [x] CHK005 Is the read-only, offline rule stated? [Completeness, Spec §FR-009] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-009 spec.md:121.

## Requirement Clarity

- [x] CHK006 Is "safe title" defined with exact rules (empty, length, separators, NUL, dot names) and its exit code and error code? [Clarity, Spec §FR-008, Clarifications] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:24-25 and 118-119: empty, over 200 bytes, `/`, `\`, `:`, NUL, `.`, `..`; exit 2, `evidence.usage.argument`.
- [x] CHK007 Is it clear where added rows go in the output and how counts treat them? [Clarity, Spec §FR-010, Clarifications] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:15-16, 20-21 and FR-010 (120): one list sorted by id, every row counted.
- [x] CHK008 Is the row shape for a revision with no record defined (id, file, null fields)? [Clarity, Gap, Plan §Design] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-002 spec.md:104-105: file `<id>.json`, the four fields null, intact false.
- [x] CHK009 Is the row id of an unreadable title file defined (store-relative path)? [Clarity, Spec §FR-005] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-005 spec.md:112-113: the id is the store-relative path.

## Requirement Consistency

- [x] CHK010 Does FR-003 (broken record gets an extra `anchor` problem) agree with the clarification that intact named rows are unchanged? [Consistency, Spec §FR-003] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:17-19 and FR-003 (107-109): only broken rows get the extra problem.
- [x] CHK011 Do the contract's problem codes and details match the spec's FR-002..FR-005 word for word? [Consistency, contracts/history-verify-title.md] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): contracts/history-verify-title.md:6-9 has the same four codes and the same detail texts as FR-002 to FR-005.
- [x] CHK012 Is the edge case "pointer marked unavailable" consistent with FR-001 (only the named ids matter)? [Consistency, Spec §Edge Cases] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:22-23 and 90-91: the mark does not matter, an empty field names nothing; FR-001 speaks of named revisions only.

## Acceptance Criteria Quality

- [x] CHK013 Is byte identity for intact titles and untitled runs stated as measurable against a named reference (the output before the change, the MG-2082 tests)? [Measurability, Spec §FR-007, §SC-003] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): FR-007 (spec.md:116-117) and SC-003 (137-139): byte-identical to the old row rule, and the MG-2082 tests unchanged.
- [x] CHK014 Does SC-001 name each planted case and the expected count, and the planted fault (the present filter) that must be caught? [Measurability, Spec §SC-001] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): SC-001 spec.md:133-135: five named cases, 5 of 5, the present filter as the planted fault.
- [x] CHK015 Does SC-002 state the number of files written (0)? [Measurability, Spec §SC-002] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): SC-002 spec.md:136: 0 files.

## Scenario and Edge Case Coverage

- [x] CHK016 Are the cases "same revision named twice", "empty field", "no title files" and "named revision intact" each given an outcome? [Coverage, Spec §Edge Cases] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:90-94 gives each of the four its outcome.
- [x] CHK017 Is the case of a missing prior (pointer revision fine, prior not stored) covered by a requirement and a scenario? [Coverage, Spec §US1 scenario 3] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): US1/3 (spec.md:49-50), FR-001 and the fourth case of SC-001.
- [x] CHK018 Is a title that has records but whose pointer names another title's record covered? [Coverage, Spec §US1 scenario 2] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): US1/2 (spec.md:47-48) and FR-004.

## Dependencies and Assumptions

- [x] CHK019 Is the dependency on MG-3632's store layout named, with the file where it is defined? [Dependency, Spec §Assumptions] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:143-144.
- [x] CHK020 Is leaving out the journal a recorded decision with its reason? [Assumption, Spec §Assumptions, research R1] -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): spec.md:145-146 and research.md R1.

## Notes

- /speckit-implement reads these boxes but does not change them.
- Author's review (2026-12-22, boxes left open for the independent reader): CHK008 and CHK011 were not met (the row
  shape of a revision with no record was only in the plan; FR-004's detail wording differed from the contract): FR-002
  and FR-004 now give the row shape and the exact detail texts. The other items are met by the sections named.
