# Counting Honesty Requirements Checklist: MG-200 Tool count target

**Purpose**: Reviewer-owned unit tests for the counting requirements (target, aliases, variants, discoverability)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means a reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is
complete. Generated items are left unchecked. `/speckit-implement` reads this state but never changes markers.

## Requirement Clarity

- [ ] CHK001 - Is it stated which single counted kind satisfies the target, and that kinds are never summed? [Clarity, Spec §Clarifications]
- [ ] CHK002 - Is "alias" defined by checkable properties (schemas, capabilities, class)? [Clarity, Spec §Clarifications]
- [ ] CHK003 - Is "variant" defined precisely enough that two reviewers classify the same tools? [Clarity, Spec §Clarifications]
- [ ] CHK004 - Is "independently parameterized" defined (own id, version, parameter ranges)? [Clarity, Spec §Assumptions]

## Requirement Completeness

- [ ] CHK005 - Are discoverability and callability both required for a counted strategy, with the tools named? [Completeness, Spec §FR-003]
- [ ] CHK006 - Is the source of each count (which discovery tool) specified? [Completeness, Spec §FR-002]
- [ ] CHK007 - Is the treatment of template aliases and metrics specified? [Completeness, Spec §Edge Cases]

## Consistency and Measurability

- [ ] CHK008 - Do the catalog fields in the data model match the functional requirements? [Consistency, Spec §FR-001]
- [ ] CHK009 - Can "the document is current" be verified byte-for-byte? [Measurability, Spec §SC-003]
- [ ] CHK010 - Is the no-padding rule stated as a testable condition (no tool added unless the target needs it)? [Measurability, Spec §FR-005]

## Scenario Coverage

- [ ] CHK011 - Is the failure scenario (an alias appears) specified with its expected outcome? [Coverage, Spec §US1]
- [ ] CHK012 - Is the stale-document scenario specified? [Coverage, Spec §US2]

## Notes

- Reviewer-owned; items intentionally unchecked.
