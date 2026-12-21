# Safety Requirements Checklist: MG-2588

**Purpose**: requirements quality of the propose promise and the fixed tool list
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer (the feature agent, asked by the brief) found the requirement well written, not that it is built.

## Requirement Completeness

- [x] CHK001 Is the set of commands under the promise defined by one source? [Completeness, Spec §FR-002]
- [x] CHK002 Are stored, refused and empty outcomes all covered by the promise? [Completeness, Spec §FR-001]
- [x] CHK003 Is the moment at which the tool list becomes fixed stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 Is "the song is unchanged" defined in terms that can be compared? [Clarity, Spec §Clarifications]
- [x] CHK005 Does each refusal have its own code? [Clarity, Spec §FR-005, FR-006]

## Requirement Consistency

- [x] CHK006 Does the allowed request without tools agree with the rule that a changed list is refused? [Consistency, Spec §FR-005, Edge Cases]
- [x] CHK007 Do the limits here agree with MG-611 (at most 20 tools, three classes)? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK008 Does every success criterion have a number and a named check? [Measurability, Spec §SC-001 to SC-003]

## Edge Case Coverage

- [x] CHK009 Are a second ask and a tool that disappears covered? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK010 Are no resend, no provider switch and offline checks stated? [Spec §FR-006, Assumptions]
