# Load Requirements Checklist: Brief adherence by constraint load

**Purpose**: Requirements quality of the load definition, rows and rate, skipped inputs, the descriptive note and the test
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is the constraint load defined, including which report part it is counted from? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 Are all row fields named, including the songs-all-passed count? [Completeness, Spec §FR-002]
- [ ] CHK003 Are totals and the per-song listing specified? [Completeness, Spec §FR-003]
- [ ] CHK004 Is the rule for inputs that are not instrument reports stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Is the rate defined precisely (over fields, rounding, unknown when nothing is given)? [Clarity, Spec §FR-002]
- [ ] CHK006 Is a field with an unknown verdict classified (given, not passed)? [Clarity, Spec §Edge Cases]
- [ ] CHK007 Is the row order stated? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK008 Do the spec, data model and contract use the same row fields and schema name? [Consistency]
- [ ] CHK009 Is load 0 handled the same way in the acceptance scenarios and the contract (rate unknown, never all passed)? [Consistency, Spec §US1/AC4]

## Acceptance Criteria Quality

- [ ] CHK010 Are the expected counts of the authored inputs objectively checkable? [Measurability, Spec §SC-001]
- [ ] CHK011 Is the planted fault named with the outcome the test must detect? [Measurability, Spec §FR-007, SC-002]
- [ ] CHK012 Is determinism stated measurably (byte-identical output)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are no inputs and mixed inputs covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Are songs with the same load sharing a row covered? [Coverage, Spec §US1/AC2]

## Boundaries and Assumptions

- [ ] CHK015 Is the descriptive note (no quality claim, no verdict change) stated? [Assumption, Spec §FR-005]
- [ ] CHK016 Is the missing CLI or MCP surface stated as out of scope? [Assumption, Spec §Assumptions]
