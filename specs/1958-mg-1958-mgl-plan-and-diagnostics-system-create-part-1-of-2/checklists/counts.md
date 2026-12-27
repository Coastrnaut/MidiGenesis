# Counts Requirements Checklist: Loop counts and repeat-fail stop

**Purpose**: Requirements quality of the counts, the repeat-fail option, the default-off guarantee, the CLI contract and the test
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is every refusal kind that counts as "refused" listed? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Are the outcomes that count as a limit stop listed? [Completeness, Spec §FR-001, Research D5]
- [x] CHK003 Are all fields of the per-run counts and the per-brief sums named? [Completeness, Spec §Key Entities, Data Model]
- [x] CHK004 Is the source of the brief id defined for the CLI and for other callers? [Completeness, Spec §FR-005, Assumptions]

## Requirement Clarity

- [x] CHK005 Is "the same located fault" defined? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "failed without a kept candidate" defined, including not-better selections? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the option's allowed range and its refusal code stated? [Clarity, Spec §US2/AC3, Data Model]

## Requirement Consistency

- [x] CHK008 Is "not better is not refused" consistent between US1/AC1 and FR-001? [Consistency]
- [x] CHK009 Is the rule order (repeat-fail last) consistent between the spec, research and contract? [Consistency, Spec §FR-004]
- [x] CHK010 Is reuse of the existing iteration bound stated without adding a new one? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK011 Can "existing runs unchanged" be checked objectively (outcome and step sequence)? [Measurability, Spec §SC-002]
- [x] CHK012 Are both planted faults named with the outcome the test must detect? [Measurability, Spec §FR-008, SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 Are fault changes and kept candidates covered as resets of the failure run? [Coverage, Spec §Edge Cases]
- [x] CHK014 Are runs that never repair covered? [Coverage, Spec §Edge Cases]

## Dependencies, Assumptions and Boundaries

- [x] CHK015 Is the paid-lane rule (PM or owner decision, offline/mock only) stated? [Assumption, Spec §FR-006]
- [x] CHK016 Is the no-quality-claim boundary stated? [Assumption, Spec §FR-007]
