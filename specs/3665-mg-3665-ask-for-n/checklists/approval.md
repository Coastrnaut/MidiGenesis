# Approval, Pilot and No-Silent-Send Requirements Checklist: MG-3665

**Purpose**: Unit tests for the approval, pilot/release and no-silent-send requirements
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is what the plan view shows listed completely (N, pilot, sheet, arm, jobs, guard, worst case)? [Completeness, Spec §FR-004]
- [ ] CHK002 Is the approval tied to the exact recorded plan (decision 201)? [Completeness, Spec §FR-005]
- [ ] CHK003 Is the pilot size defined for every N, including N under 4? [Completeness, Spec §FR-003, US1]
- [ ] CHK004 Is the release step defined as an explicit action only? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "a known song kind" defined? [Clarity, Assumptions]
- [ ] CHK006 Is the count's accepted wording and range defined? [Clarity, Spec §FR-001, FR-010]

## Requirement Consistency

- [ ] CHK007 Are the guards stated as the runner's own, not a second set? [Consistency, Spec §FR-007]
- [ ] CHK008 Is the single-Create fallback for non-batch sentences consistent with MG-3660? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [ ] CHK009 Are the send counts at each step measurable? [Measurability, Spec §SC-001, SC-002]

## Scenario Coverage

- [ ] CHK010 Are pause, stop and spend-refusal outcomes during the pilot addressed? [Exception, Spec §US3]
- [ ] CHK011 Is resuming after the studio closes addressed? [Recovery, Edge Cases]
- [ ] CHK012 Is a changed sentence after the plan addressed? [Edge Case]
- [ ] CHK013 Is cancelling the plan (closing the view before Approve) addressed? [Gap]

## Non-Functional

- [ ] CHK014 Are the view's controls named and keyboard reachable? [Gap, Accessibility]
