# Acceptance Requirements Checklist: MG-3359

**Purpose**: Requirements quality for combined acceptance of parts of several candidates
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation is done.

## Clarity

- [x] CHK001 - Is the combined result defined exactly (order of parts, what "nothing else changed" means)? [Clarity, Spec §FR-002, §SC-001]
- [x] CHK002 - Is overlap defined with a checkable rule, and is it consistent between Clarifications and the requirement (refusal at preview or at acceptance)? [Consistency, Spec §FR-002, §Clarifications]
- [x] CHK003 - Is the part limit stated with a number? [Clarity, Spec §FR-001]

## Completeness

- [x] CHK004 - Is the content of the one decision listed field by field? [Completeness, Spec §FR-003]
- [x] CHK005 - Is behaviour when the decision text would be too long specified (refuse, never truncate)? [Gap]
- [x] CHK006 - Are all MG-508 refusals carried over by name? [Completeness, Spec §FR-005]

## Coverage

- [x] CHK007 - Is single-part equivalence with the existing acceptance required, including the preview hash? [Coverage, Spec §FR-006]
- [x] CHK008 - Are both candidates required to remain unchanged and not recorded as parents? [Spec §FR-004]
- [x] CHK009 - Is exact undo after a combined acceptance required? [Recovery, Spec §FR-007]

## Boundaries

- [x] CHK010 - Is the studio window control part separated as a split? [Spec §Assumptions]
