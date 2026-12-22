# Read-back Checklist: MG-3329 Brief read-back with field sources

**Purpose**: Requirements quality for field sources, edits, equivalence and the no-send and no-file rules
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text good enough; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all six fields and their order named? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the source rule given for every field (when it is stated, inferred, default or edited)? [Completeness, data-model]
- [ ] CHK003 Is the refusal without a brief (`--read-back` with no `--prompt`) defined with its exit code? [Gap, Spec §Edge Cases]
- [ ] CHK004 Is what happens to `--out`/`--project` given with `--read-back` stated? [Gap]

## Requirement Clarity

- [ ] CHK005 Is "inferred" defined apart from "default"? [Clarity, Spec §Assumptions]
- [ ] CHK006 Are the number-word forms read and not read listed with examples? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK007 Is the JSON schema id named and its field set defined? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK008 Do the edit flags in FR-004 match the clarification (tempo, key, meter, bars) and the contract? [Consistency]
- [ ] CHK009 Is the length edit's effect on sections the same in FR-004, SC-002 and the data model? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 Are the draft fixtures quoted so SC-001 can be counted? [Measurability, Spec §US1-US3]
- [ ] CHK011 Are both planted faults named with the tests that must catch them? [Measurability, Spec §SC-005]
- [ ] CHK012 Is the no-send measure concrete (what is counted and the expected count)? [Measurability, Spec §SC-004, Clarifications]

## Scope and Dependencies

- [ ] CHK013 Is the proposed split (studio panel, MCP tool, song create) stated as out of scope? [Scope, Spec §Assumptions]
- [ ] CHK014 Is the change to generation without `--read-back` (number-word tempos) bounded and named? [Scope, Spec §FR-008]

## Notes

- `/speckit-implement` reads this file and does not change it.
