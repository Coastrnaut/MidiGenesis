# Prompt Requirements Checklist: MG-2709

**Purpose**: Requirements-quality review of the optional plan.grammar block
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement text satisfies the item.

## Requirement Completeness

- [x] CHK001 - Is the default state of the option stated? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the request kinds that receive the block named (plan, repair) and the ones that do not (version 1, from-spec)? [Completeness, Spec §FR-002, §FR-006]
- [x] CHK003 - Is the exact text that is appended (separator, header, grammar source) specified byte for byte? [Completeness, Spec §FR-002, contract]

## Requirement Clarity

- [x] CHK004 - Is "the grammar" defined as one specific published text? [Clarity, Spec §FR-002, research R2]
- [x] CHK005 - Is the header's content specified (reference only, adds no rule)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 - Is the order relative to the lessons block consistent between spec and contract? [Consistency, Spec §Edge Cases, contract]
- [x] CHK007 - Do the pin requirements (existing unchanged, new pinned) agree across spec and plan? [Consistency, Spec §FR-003, §FR-004]

## Acceptance Criteria Quality

- [x] CHK008 - Are the versions to be covered (2 to 7) and request kinds counted in the success criteria? [Measurability, Spec §SC-001]

## Edge Cases and Assumptions

- [x] CHK009 - Is behaviour when the grammar text changes stated (block follows the current grammar, header pin only)? [Edge Case, Spec §Edge Cases]
- [x] CHK010 - Is the absence of a person-facing switch recorded as an assumption? [Assumption, Spec §Assumptions]
- [x] CHK011 - Are unchanged max tokens and user turns stated? [Non-Functional, Spec §FR-006]
- [x] CHK012 - Is the offline, no-send nature stated? [Non-Functional, Spec §FR-005]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
