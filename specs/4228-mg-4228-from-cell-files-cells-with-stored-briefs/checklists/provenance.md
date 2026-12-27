# Provenance Checklist: A song that was sent with a stored brief can be filed (MG-4228)

**Purpose**: Are the requirements about the record's truth, the refusals and the unchanged records complete and clear?
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

The reviewer owns the boxes. `[x]` means that the requirement is well written, not that the program does it. Someone who did not write the spec judges them.

## Requirement Completeness

- [x] CHK001 Is every place of the record that names the brief listed with the hash it holds? [Completeness, Spec §FR-002, §FR-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK002 Are the refusals listed for a missing list, a wrong list, a missing entry and a changed brief? [Completeness, Spec §FR-005, §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK003 Is it said what a malformed list or an unreadable brief file leads to? [Completeness, Contract] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK004 Is the content of each message fixed (the cell, both hashes, what to do)? [Completeness, Spec §FR-005, §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Clarity

- [x] CHK005 Are "stored brief", "pool brief" and "list of stored briefs" defined and used in one way? [Clarity, Spec "The words used here"] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK006 Is it clear which hash is "the plan's hash" when the brief is compared and when the list is compared? [Clarity, Spec §FR-004, §FR-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK007 Is the place where the list is looked for exact? [Clarity, Spec §FR-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK008 Can "byte for byte as before" be measured, and against which program? [Measurability, Spec §FR-010, §SC-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Consistency

- [x] CHK009 Do User Story 1, FR-003 and the data model name the same hash for the header's brief? [Consistency] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK010 Does FR-007 (only the filed cell's brief) agree with FR-004 (the hash of the whole list)? [Consistency] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK011 Do the clarifications agree with FR-003, FR-004, FR-006, FR-007 and FR-010? [Consistency] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Scenario and Edge Case Coverage

- [x] CHK012 Are requirements given for a brief with other line ends and for one without a last line end? [Edge Case, Spec "Edge Cases"] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK013 Is a pool brief outside the ranges for new briefs covered? [Edge Case, Spec "Edge Cases"] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK014 Are joined songs and songs accepted after a safety stop covered? [Coverage, Spec "Edge Cases"] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK015 Is it said what happens when `--sent-briefs` is given for a plan without stored briefs? [Coverage, Spec User Story 3] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK016 Is it said that the pool's brief is never used in place of a stored one? [Coverage, Spec §FR-006] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Acceptance Criteria Quality

- [x] CHK017 Has every requirement about behaviour (FR-001 to FR-011, FR-014) a scenario, an edge case or a criterion that shows it? [Traceability] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK018 Can SC-001 to SC-004 each be counted? [Measurability, Spec §SC-001–SC-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Dependencies and Assumptions

- [x] CHK019 Is it stated that the run folder does not hold the briefs, and what follows from that? [Assumption, Spec "Assumptions"] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK020 Is it stated that nothing is sent and that tests use made-up texts only? [Completeness, Spec §FR-011, §FR-013] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Public page

- [x] CHK021 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-012] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
