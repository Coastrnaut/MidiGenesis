# Privacy Requirements Checklist: Withheld track names in the serialized next request

**Purpose**: Review the MG-2623 requirements before tasks and analyze
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-writing criterion met.

## Completeness

- [ ] CHK001 Are all routes that can carry tool answers named, with the reason any route needs no byte check? [Completeness, Spec §FR-005, Research D3]
- [ ] CHK002 Are all parts of the request covered (system, turns, tool calls, tool answers)? [Completeness, Spec §FR-001]
- [ ] CHK003 Is the source of the tool answers required to be the real tools? [Completeness, Spec §FR-003]
- [ ] CHK004 Is the action on a found leak stated? [Completeness, Spec §FR-006]

## Clarity

- [ ] CHK005 Is "contains a name" defined (case-insensitive, distinctive part)? [Clarity, Clarifications Q2]
- [ ] CHK006 Is the layer order between the tool loop and the route stated? [Clarity, Clarifications Q1]
- [ ] CHK007 Is the alias form defined? [Clarity, Spec §Key Entities]

## Consistency and Measurability

- [ ] CHK008 Do SC-001 and the acceptance scenarios name the same names and aliases? [Consistency, Spec §US1-1, §SC-001]
- [ ] CHK009 Is a negative control required so the check can fail? [Measurability, Spec §FR-004, §SC-002]
- [ ] CHK010 Is a non-empty request required so the check cannot pass vacuously? [Measurability, Spec §US1-2]
- [ ] CHK011 Must the bytes be valid JSON? [Measurability, Clarifications Q3]

## Coverage

- [ ] CHK012 Are role-word names and punctuated names covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is the alias-to-name restoration for tool calls covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Are AC-2..AC-4 explicitly out of scope with a proposed split? [Scope, Spec §Assumptions]
- [ ] CHK015 Is it stated that no provider is contacted and no request is sent? [Assumption, Spec §Assumptions]
