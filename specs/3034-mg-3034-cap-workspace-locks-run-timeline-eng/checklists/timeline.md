# Run Timeline Requirements Checklist (MG-3034)

**Purpose**: Unit tests for the requirements of the run timeline
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Marks and order

- [x] CHK001 - Is every not-accepted kind assigned to exactly one mark (rejected or stopped)? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is run order defined without depending on wall-clock time? [Clarity, Spec §FR-002, Edge Cases]
- [x] CHK003 - Are the fields of each timeline entry listed? [Completeness, Spec §FR-001]

## Cascade

- [x] CHK004 - Is "earliest cascading failure" defined by a checkable rule, including the minimum chain length? [Clarity, Spec §FR-003]
- [x] CHK005 - Is the no-cascade case (last part accepted, single-part chain) defined? [Edge Case, Spec §US2]
- [x] CHK006 - Are mixed-mark chains and chains across stages addressed? [Coverage, Spec §Edge Cases, Clarifications]
- [x] CHK007 - Is the run with no parts at all addressed? [Edge Case, Spec §Edge Cases]

## Invariance

- [x] CHK008 - Is byte-identity required for outputs of all-accepted runs? [Completeness, Spec §FR-004]
- [x] CHK009 - Is it stated that the timeline sends nothing and changes nothing? [Completeness, Spec §FR-005]
- [x] CHK010 - Is the text line's wording defined? [Clarity, Clarifications]

## Acceptance criteria

- [x] CHK011 - Do both halves of the sentence have planted false timelines the oracle must reject? [Measurability, Spec §SC-003]
- [x] CHK012 - Is the planted run defined precisely enough (which parts fail, which kinds) to fix the expected timeline? [Measurability, Spec §US1, SC-001]
