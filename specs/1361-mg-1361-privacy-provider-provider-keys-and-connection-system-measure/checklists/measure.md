# Measurement and Consent Checklist: MG-1361

**Purpose**: Unit tests for the requirements on brief-connection detection, the fitted timeout, the capability check
after approval, replay and the split
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is the length of the planted brief connection and the repeat count of the proof stated? [Completeness, Spec §FR-001, §SC-001] (met: FR-001 (20 ms) and SC-001 (20 of 20 runs))
- [x] CHK002 - Is the outcome defined when the observer samples too coarsely? [Completeness, Spec §FR-002, §US1 scenario 3] (met: FR-002 and Story 1 scenario 3: gap over 10 ms is never clean (plan: observer_too_coarse, exit 2))
- [x] CHK003 - Is the fitted-timeout rule given with its bounds for each provider? [Completeness, Spec §FR-003, §Clarifications] (met: Clarifications Q1: Claude 60 s + output/30, 120..600 s; local 60 s + output/40, 300..900 s)
- [x] CHK004 - Are the capability results (supported, rejected, unknown, declared) each defined? [Completeness, Spec §Key Entities, §Clarifications] (met: Key Entities Capability result and Clarifications Q3)

## Requirement Clarity

- [x] CHK005 - Is "set by the person" defined for a timeout? [Clarity, Spec §Clarifications, §FR-004] (met: Clarifications Q2: parameter source override)
- [x] CHK006 - Is "rejected" told apart from "unknown" by an observable server answer? [Clarity, Spec §Clarifications] (met: Clarifications Q3: explicit HTTP 400 naming schema or tools = rejected; else unknown)
- [x] CHK007 - Is the shape and size of the check request stated? [Clarity, Spec §Clarifications] (met: Clarifications Q3: one-field schema, one no-op tool, 16 output tokens)

## Requirement Consistency

- [x] CHK008 - Does FR-006 (rejected capability turns off the flag) agree with the existing refuse-before-send rule? [Consistency, Plan §Code facts] (met: FR-006 rewritten at the plan step to use the stored support flags (providersettings.h:39-43 rule))
- [x] CHK009 - Does the change of the record's capability field agree with "records read back unchanged" (FR-008)? [Consistency, Spec §Edge Cases, §Assumptions] (met: Edge Cases second bullet and FR-008: old records keep not probed; only new records gain the value)

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-003 be measured without waiting out a real long timeout? [Measurability, Spec §SC-003] (met: SC-003 rewritten at the plan step: configured chain timeout equals the fitted one (no wait))
- [x] CHK011 - Are SC-004 and SC-005 counted on recording stand-ins? [Measurability, Spec §SC-004, §SC-005, §FR-009] (met: FR-009 recording stand-ins; SC-004/005 counted requests)

## Scenario and Edge Coverage

- [x] CHK012 - Is a check request that times out covered? [Coverage, Spec §Edge Cases] (met: Edge Cases first bullet: timeout gives unknown, declared settings used)
- [x] CHK013 - Is a model list that already reports tool support covered? [Coverage, Spec §Edge Cases] (met: Edge Cases third bullet: listed tool support used, no tools check)
- [x] CHK014 - Is the observer-unavailable case kept as never clean? [Coverage, Spec §Edge Cases] (met: Edge Cases fourth bullet)

## Consent, Spend and Dependencies

- [x] CHK015 - Is "only after approval, at most once per connection, before the first real request" stated? [Spec §FR-005] (met: FR-005)
- [x] CHK016 - Is "no check request to a paid provider" stated? [Spec §FR-007] (met: FR-007 and Story 3 scenario 4)
- [x] CHK017 - Is the boundary with packet capture (MG-1343) stated? [Dependency, Spec §Clarifications] (met: Clarifications Q4: packet capture is MG-1343)
- [x] CHK018 - Are the split parts and the contract change of MG-657 named? [Assumption, Spec §Assumptions, Plan §Summary] (met: Assumptions and plan Summary table (MG-1361, MG-1361a, MG-1361b, MG-1361b-gui) and Constitution Check note)
