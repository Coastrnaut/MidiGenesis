# Provenance Checklist: A song that was sent with a stored brief can be filed (MG-4228)

**Purpose**: Are the requirements about the record's truth, the refusals and the unchanged records complete and clear?
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

The reviewer owns the boxes. `[x]` means that the requirement is well written, not that the program does it. Someone who did not write the spec judges them.

## Requirement Completeness

- [ ] CHK001 Is every place of the record that names the brief listed with the hash it holds? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK002 Are the refusals listed for a missing list, a wrong list, a missing entry and a changed brief? [Completeness, Spec §FR-005, §FR-006]
- [ ] CHK003 Is it said what a malformed list or an unreadable brief file leads to? [Completeness, Contract]
- [ ] CHK004 Is the content of each message fixed (the cell, both hashes, what to do)? [Completeness, Spec §FR-005, §FR-006]

## Requirement Clarity

- [ ] CHK005 Are "stored brief", "pool brief" and "list of stored briefs" defined and used in one way? [Clarity, Spec "The words used here"]
- [ ] CHK006 Is it clear which hash is "the plan's hash" when the brief is compared and when the list is compared? [Clarity, Spec §FR-004, §FR-005]
- [ ] CHK007 Is the place where the list is looked for exact? [Clarity, Spec §FR-004]
- [ ] CHK008 Can "byte for byte as before" be measured, and against which program? [Measurability, Spec §FR-010, §SC-004]

## Requirement Consistency

- [ ] CHK009 Do User Story 1, FR-003 and the data model name the same hash for the header's brief? [Consistency]
- [ ] CHK010 Does FR-007 (only the filed cell's brief) agree with FR-004 (the hash of the whole list)? [Consistency]
- [ ] CHK011 Do the clarifications agree with FR-003, FR-004, FR-006, FR-007 and FR-010? [Consistency]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are requirements given for a brief with other line ends and for one without a last line end? [Edge Case, Spec "Edge Cases"]
- [ ] CHK013 Is a pool brief outside the ranges for new briefs covered? [Edge Case, Spec "Edge Cases"]
- [ ] CHK014 Are joined songs and songs accepted after a safety stop covered? [Coverage, Spec "Edge Cases"]
- [ ] CHK015 Is it said what happens when `--sent-briefs` is given for a plan without stored briefs? [Coverage, Spec User Story 3]
- [ ] CHK016 Is it said that the pool's brief is never used in place of a stored one? [Coverage, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK017 Has every requirement about behaviour (FR-001 to FR-011, FR-014) a scenario, an edge case or a criterion that shows it? [Traceability]
- [ ] CHK018 Can SC-001 to SC-004 each be counted? [Measurability, Spec §SC-001–SC-004]

## Dependencies and Assumptions

- [ ] CHK019 Is it stated that the run folder does not hold the briefs, and what follows from that? [Assumption, Spec "Assumptions"]
- [ ] CHK020 Is it stated that nothing is sent and that tests use made-up texts only? [Completeness, Spec §FR-011, §FR-013]

## Public page

- [ ] CHK021 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-012]
