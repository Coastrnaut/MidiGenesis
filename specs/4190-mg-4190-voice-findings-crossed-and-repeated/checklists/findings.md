# Findings Requirements Quality Checklist: MG-4190

**Purpose**: Unit tests for the requirements of MG-4190 (counted places versus findings, values kept, part rule, repeated leading tones, readers, tests)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement text to meet the item; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is every kind of counted place (crossed parts, repeated then resolved, repeated) named with its mark in one place? [Completeness, Spec §FR-002, §FR-004, Key Entities] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Key Entities spec.md:167-169 names all three marks in one place, in words and as written in the output; FR-002 and FR-004 use the same three.
- [x] CHK002 Is it stated which readers report findings and that each one changes without its own code change? [Completeness, Spec §FR-006, Plan §Readers] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK003 Are the stored readings that may change (goldens) named, with what happens to a golden that changes and to a hash-frozen fixture? [Completeness, Spec §FR-007, §FR-008, Research R4] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK004 Is the text output of the check for counted places specified, not only the JSON output? [Completeness, Spec §FR-010, Contract] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Requirement Clarity

- [x] CHK005 Is "the parts crossed" defined by which part sounds which pitch before and after, without reference to register rank alone? [Clarity, Spec §FR-002] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-002 spec.md:137-142 defines crossing by which part sounds the lower and the upper pitch before and after; rank only selects the pair.
- [x] CHK006 Is "still parallel when paired by part" tied to one named rule rather than left to judgment? [Clarity, Spec §FR-002, Assumptions] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-002 spec.md:139-140 names the rule of voice.parallel_perfect_rate_v2; its definition (src/analysis/metric_versioned.cpp:367) says the same: both move, same direction, 0 or 7 at both onsets.
- [x] CHK007 Is "the parts cannot be told apart" defined by countable conditions (one part sounds both pitches; a pitch sounded by two or more parts; no part found)? [Clarity, Spec §FR-003, Research R2] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK008 Is "resolves after the repeats" defined by the first different pitch and the version-1 resolution step? [Clarity, Spec §FR-004] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK009 Is "repetition" limited to the same pitch, with another octave stated as not a repetition? [Clarity, Spec §Edge Cases] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:123 and FR-004 spec.md:145 ("the same pitch").

## Requirement Consistency

- [x] CHK010 Do AC-1 ("dropped or marked as crossed") and AC-2 ("is no finding") agree with FR-001 (every counted place stays counted), and does the spec say how? [Consistency, Spec §Clarifications, Assumptions] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK011 Is the invariant "(findings plus counted places) over observations equals each raw value" stated the same way in the user story, the requirements and the data model? [Consistency, Spec §US3, Data Model] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK012 Are US2 scenario 2 (B4, B4, A4) and SC-002 (1 finding, today 2) consistent about which B4 is the finding? [Consistency, Spec §US2, §SC-002] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK013 Is the rule outcome of the check (findings or clean) defined consistently with counted places not counting? [Consistency, Spec §US1, Contract] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:57-58 (outcome clean) and contracts/metric-report.md:12 (counted places do not count).

## Acceptance Criteria Quality

- [x] CHK014 Can SC-003 (0 values change) be measured against a named baseline rather than a remembered one? [Measurability, Spec §SC-003, Plan §Readers] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK015 (the repair seen by an independent reader: yes, SC-001 gives today's count for each of its three cases, SC-002 for both, SC-005 refers to them, spec.md:178-185; C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, block 4, kept as reads-nightB4-fixed-1230b.md, sha256 b6de9111fb, read at cd0451833d) Does each success criterion give today's count beside the expected one, so the planted build is visibly caught? [Measurability, Spec §SC-001, §SC-002, §SC-005] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): SC-001 (today 1; the held notes 1 each when taken as moving) and SC-002 (today 1 and 2), spec.md:175-177; SC-005 refers to these three. -> (reader acac, 2026-12-23: wrong; SC-001 and SC-005 repaired in Clarifications 2026-12-23, open for the next reader)

## Scenario Coverage

- [x] CHK016 Is a true parallel fifth without crossing covered as still reported (no false negative)? [Coverage, Spec §US1 scenario 2, §FR-005] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK017 Is a crossing that is still parallel by part covered as reported? [Coverage, Spec §US1 scenario 3] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK018 Is a leading tone that leaves without resolving after repeats covered, with where the finding is placed? [Coverage, Spec §US2 scenario 2] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK019 Are songs without crossings or repeats covered as byte-for-byte unchanged output? [Coverage, Spec §US3 scenario 3, §FR-007] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Edge Case Coverage

- [x] CHK020 Are a repeated run at the end of a line, several repeats, one track holding both pitches, drums and unpitched tracks each addressed? [Edge Case, Spec §Edge Cases] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): End of a line spec.md:126-127, several repeats 124-125, one track with both pitches 115-116, drums and unpitched tracks 129.
- [x] CHK021 Is it stated that repeated sevenths stay as they are and why? [Edge Case, Spec §Assumptions, §Clarifications] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Tests and Planted Faults

- [x] CHK022 Does each acceptance scenario name a test on the person's way (the theory check of a song file) and its planted fault? [Traceability, Spec §FR-009, Quickstart] -> repaired on feaf0af515 (FR-009: US1 and US2 through the theory check, US3 by the reading check); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-009 spec.md:160-162 fixes the way per story and quickstart.md:9-15 gives each criterion its check and its planted fault. (The fault of the AC-3 row, "crossed pairs always counted", is missing among the four patches named at quickstart.md:7.)
- [x] CHK023 Is a planted fault named for the value invariant itself (counted places left out of it)? [Coverage, Quickstart] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): quickstart.md:15 "counted places dropped from the invariant" and the patch planted-4190-drop.

## Dependencies and Assumptions

- [x] CHK024 Is the dependency on the v2 part rule recorded as a reference only (its values unchanged)? [Dependency, Spec §Assumptions, Research R1] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> reopened: the spec texts it rests on were changed on fix/mg-4190-4156-reader-ii feaf0af515 after reader II judged them (US1 scenario 5, FR-002, FR-009, SC-001, SC-005, edge cases, research R1, quickstart); open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:186-187 (its rule is the test) and 192 (no metric formula or definitions hash changes); research.md R1.
- [x] CHK025 Is it stated that no metric registry row, metric formula, definitions hash or MGL schema changes? [Assumption, Spec §Assumptions] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Notes

- Boxes are left for a reader; /speckit-implement reads the state but does not change it.
