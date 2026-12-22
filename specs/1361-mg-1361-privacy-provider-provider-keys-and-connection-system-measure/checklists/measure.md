# Measurement and Consent Checklist: MG-1361

**Purpose**: Unit tests for the requirements on brief-connection detection, the fitted timeout, the capability check
after approval, replay and the split
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is the length of the planted brief connection and the repeat count of the proof stated? [Completeness, Spec §FR-001, §SC-001]
- [ ] CHK002 - Is the outcome defined when the observer samples too coarsely? [Completeness, Spec §FR-002, §US1 scenario 3]
- [ ] CHK003 - Is the fitted-timeout rule given with its bounds for each provider? [Completeness, Spec §FR-003, §Clarifications]
- [ ] CHK004 - Are the capability results (supported, rejected, unknown, declared) each defined? [Completeness, Spec §Key Entities, §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "set by the person" defined for a timeout? [Clarity, Spec §Clarifications, §FR-004]
- [ ] CHK006 - Is "rejected" told apart from "unknown" by an observable server answer? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the shape and size of the check request stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Does FR-006 (rejected capability turns off the flag) agree with the existing refuse-before-send rule? [Consistency, Plan §Code facts]
- [ ] CHK009 - Does the change of the record's capability field agree with "records read back unchanged" (FR-008)? [Consistency, Spec §Edge Cases, §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK010 - Can SC-003 be measured without waiting out a real long timeout? [Measurability, Spec §SC-003]
- [ ] CHK011 - Are SC-004 and SC-005 counted on recording stand-ins? [Measurability, Spec §SC-004, §SC-005, §FR-009]

## Scenario and Edge Coverage

- [ ] CHK012 - Is a check request that times out covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is a model list that already reports tool support covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the observer-unavailable case kept as never clean? [Coverage, Spec §Edge Cases]

## Consent, Spend and Dependencies

- [ ] CHK015 - Is "only after approval, at most once per connection, before the first real request" stated? [Spec §FR-005]
- [ ] CHK016 - Is "no check request to a paid provider" stated? [Spec §FR-007]
- [ ] CHK017 - Is the boundary with packet capture (MG-1343) stated? [Dependency, Spec §Clarifications]
- [ ] CHK018 - Are the split parts and the contract change of MG-657 named? [Assumption, Spec §Assumptions, Plan §Summary]
