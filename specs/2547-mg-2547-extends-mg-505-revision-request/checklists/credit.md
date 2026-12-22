# Credit Requirements Checklist: MG-2547 Model credit through merge promotion

**Purpose**: Unit tests for the requirements writing of MG-2547
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Is "model credit" defined as a concrete stored label? [Completeness, Spec §Assumptions]
- [ ] CHK002 - Is it stated which versions may carry the credit and which may not (narrowing)? [Gap]
- [ ] CHK003 - Is the no-provider candidate case covered? [Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Is "as today" in FR-002 specific about author, operation, parents and decision? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is the planted case defined so it fails only through the credit check? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK006 - Is storing the label consistent with "no stored format change" and old-version replay? [Consistency, Spec §FR-005]
- [ ] CHK007 - Is the rule consistent with MG-508 partial acceptance already keeping the label? [Consistency, Spec §Context]

## Acceptance Criteria Quality

- [ ] CHK008 - Is the test named with its planted case? [Measurability, Spec §FR-006]
- [ ] CHK009 - Are SC-001 and SC-002 countable with named tests? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are conflicts, named-alternative promotion and old versions covered? [Edge Case]
- [ ] CHK011 - Is a merge of two person branches (no candidate) excluded from carrying a label? [Gap]

## Non-Functional and Privacy

- [ ] CHK012 - Are labels-only rules (no key-like text, no credentials) stated? [Spec §Edge Cases]
- [ ] CHK013 - Is offline / no provider call stated? [Spec §FR-006]
- [ ] CHK014 - Is it stated that no GUI change is needed? [Spec §Assumptions]

## Notes

- Reviewed in a separate step after generation.
