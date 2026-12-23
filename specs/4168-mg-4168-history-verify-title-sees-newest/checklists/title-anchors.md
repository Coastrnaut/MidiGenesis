# Verification Integrity Checklist: history verify --title never leaves out a broken newest revision

**Purpose**: Unit tests for the requirements of MG-4168 (which revisions a title check covers, how broken ones are
named, byte identity, prov refusal, unsafe titles, tests)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means an independent reviewer judged the requirement written well enough; it says nothing about the code. Every
box is left open for that reader (lead rule).

## Requirement Completeness

- [ ] CHK001 Does the spec name every title file and field whose revision is checked (pointer revision, pointer prior, trusted revision)? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the problem codes listed for every way a named revision can be wrong (missing, broken, other title, title file not JSON)? [Completeness, Spec §FR-002..FR-005]
- [ ] CHK003 Does each problem's detail name the file and field that names the revision? [Completeness, Spec §FR-002..FR-004]
- [ ] CHK004 Is the prov refusal specified for every case of FR-002..FR-005, including that no output file is written? [Completeness, Spec §FR-006]
- [ ] CHK005 Is the read-only, offline rule stated? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK006 Is "safe title" defined with exact rules (empty, length, separators, NUL, dot names) and its exit code and error code? [Clarity, Spec §FR-008, Clarifications]
- [ ] CHK007 Is it clear where added rows go in the output and how counts treat them? [Clarity, Spec §FR-010, Clarifications]
- [ ] CHK008 Is the row shape for a revision with no record defined (id, file, null fields)? [Clarity, Gap, Plan §Design]
- [ ] CHK009 Is the row id of an unreadable title file defined (store-relative path)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK010 Does FR-003 (broken record gets an extra `anchor` problem) agree with the clarification that intact named rows are unchanged? [Consistency, Spec §FR-003]
- [ ] CHK011 Do the contract's problem codes and details match the spec's FR-002..FR-005 word for word? [Consistency, contracts/history-verify-title.md]
- [ ] CHK012 Is the edge case "pointer marked unavailable" consistent with FR-001 (only the named ids matter)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK013 Is byte identity for intact titles and untitled runs stated as measurable against a named reference (the output before the change, the MG-2082 tests)? [Measurability, Spec §FR-007, §SC-003]
- [ ] CHK014 Does SC-001 name each planted case and the expected count, and the planted fault (the present filter) that must be caught? [Measurability, Spec §SC-001]
- [ ] CHK015 Does SC-002 state the number of files written (0)? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK016 Are the cases "same revision named twice", "empty field", "no title files" and "named revision intact" each given an outcome? [Coverage, Spec §Edge Cases]
- [ ] CHK017 Is the case of a missing prior (pointer revision fine, prior not stored) covered by a requirement and a scenario? [Coverage, Spec §US1 scenario 3]
- [ ] CHK018 Is a title that has records but whose pointer names another title's record covered? [Coverage, Spec §US1 scenario 2]

## Dependencies and Assumptions

- [ ] CHK019 Is the dependency on MG-3632's store layout named, with the file where it is defined? [Dependency, Spec §Assumptions]
- [ ] CHK020 Is leaving out the journal a recorded decision with its reason? [Assumption, Spec §Assumptions, research R1]

## Notes

- /speckit-implement reads these boxes but does not change them.
- Author's review (2026-12-22, boxes left open for the independent reader): CHK008 and CHK011 were not met (the row
  shape of a revision with no record was only in the plan; FR-004's detail wording differed from the contract): FR-002
  and FR-004 now give the row shape and the exact detail texts. The other items are met by the sections named.
