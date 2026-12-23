# Findings Requirements Quality Checklist: MG-4190

**Purpose**: Unit tests for the requirements of MG-4190 (counted places versus findings, values kept, part rule, repeated leading tones, readers, tests)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement text to meet the item; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is every kind of counted place (crossed parts, repeated then resolved, repeated) named with its mark in one place? [Completeness, Spec §FR-002, §FR-004, Key Entities] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look
- [x] CHK002 Is it stated which readers report findings and that each one changes without its own code change? [Completeness, Spec §FR-006, Plan §Readers] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK003 Are the stored readings that may change (goldens) named, with what happens to a golden that changes and to a hash-frozen fixture? [Completeness, Spec §FR-007, §FR-008, Research R4] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK004 Is the text output of the check for counted places specified, not only the JSON output? [Completeness, Spec §FR-010, Contract] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Requirement Clarity

- [ ] CHK005 Is "the parts crossed" defined by which part sounds which pitch before and after, without reference to register rank alone? [Clarity, Spec §FR-002] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look
- [ ] CHK006 Is "still parallel when paired by part" tied to one named rule rather than left to judgment? [Clarity, Spec §FR-002, Assumptions] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look
- [x] CHK007 Is "the parts cannot be told apart" defined by countable conditions (one part sounds both pitches; a pitch sounded by two or more parts; no part found)? [Clarity, Spec §FR-003, Research R2] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK008 Is "resolves after the repeats" defined by the first different pitch and the version-1 resolution step? [Clarity, Spec §FR-004] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [ ] CHK009 Is "repetition" limited to the same pitch, with another octave stated as not a repetition? [Clarity, Spec §Edge Cases] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look

## Requirement Consistency

- [x] CHK010 Do AC-1 ("dropped or marked as crossed") and AC-2 ("is no finding") agree with FR-001 (every counted place stays counted), and does the spec say how? [Consistency, Spec §Clarifications, Assumptions] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK011 Is the invariant "(findings plus counted places) over observations equals each raw value" stated the same way in the user story, the requirements and the data model? [Consistency, Spec §US3, Data Model] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK012 Are US2 scenario 2 (B4, B4, A4) and SC-002 (1 finding, today 2) consistent about which B4 is the finding? [Consistency, Spec §US2, §SC-002] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [ ] CHK013 Is the rule outcome of the check (findings or clean) defined consistently with counted places not counting? [Consistency, Spec §US1, Contract] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look

## Acceptance Criteria Quality

- [x] CHK014 Can SC-003 (0 values change) be measured against a named baseline rather than a remembered one? [Measurability, Spec §SC-003, Plan §Readers] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [ ] CHK015 Does each success criterion give today's count beside the expected one, so the planted build is visibly caught? [Measurability, Spec §SC-001, §SC-002, §SC-005] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look

## Scenario Coverage

- [x] CHK016 Is a true parallel fifth without crossing covered as still reported (no false negative)? [Coverage, Spec §US1 scenario 2, §FR-005] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK017 Is a crossing that is still parallel by part covered as reported? [Coverage, Spec §US1 scenario 3] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK018 Is a leading tone that leaves without resolving after repeats covered, with where the finding is placed? [Coverage, Spec §US2 scenario 2] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK019 Are songs without crossings or repeats covered as byte-for-byte unchanged output? [Coverage, Spec §US3 scenario 3, §FR-007] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Edge Case Coverage

- [ ] CHK020 Are a repeated run at the end of a line, several repeats, one track holding both pitches, drums and unpitched tracks each addressed? [Edge Case, Spec §Edge Cases] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look
- [x] CHK021 Is it stated that repeated sevenths stay as they are and why? [Edge Case, Spec §Assumptions, §Clarifications] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Tests and Planted Faults

- [ ] CHK022 Does each acceptance scenario name a test on the person's way (the theory check of a song file) and its planted fault? [Traceability, Spec §FR-009, Quickstart] -> repaired on feaf0af515 (FR-009: US1 and US2 through the theory check, US3 by the reading check); open for a second look
- [ ] CHK023 Is a planted fault named for the value invariant itself (counted places left out of it)? [Coverage, Quickstart] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look

## Dependencies and Assumptions

- [ ] CHK024 Is the dependency on the v2 part rule recorded as a reference only (its values unchanged)? [Dependency, Spec §Assumptions, Research R1] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look
- [x] CHK025 Is it stated that no metric registry row, metric formula, definitions hash or MGL schema changes? [Assumption, Spec §Assumptions] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Notes

- Boxes are left for a reader; /speckit-implement reads the state but does not change it.
