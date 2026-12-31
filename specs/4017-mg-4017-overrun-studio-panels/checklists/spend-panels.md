# Spend Panels Checklist: MG-4017

**Purpose**: Are the requirements for the figures and the limit in the two panels clear and honest?
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Review Ownership**: A reader ticks an item only when the requirement is well written. `[x]` says nothing about finished code.

## Requirement Completeness

- [x] CHK001 Are the allowed values of the limit and the meaning of 0 stated? [Completeness, Spec §FR-001]
- [x] CHK002 Is it stated what the person reads about the effect of the limit, with what happens to answers already paid for? [Completeness, Spec §FR-004]
- [x] CHK003 Are the parts that a row shows for a call over its estimate all named? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 Is "can't be compared" defined by named cases? [Clarity, Spec §US2 scenario 3]
- [x] CHK005 Is it clear when a problem is shown, before or after saving? [Clarity, Spec §FR-002]
- [x] CHK006 Is it clear which input belongs to the estimate when context was kept from earlier turns? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 Do the panel and the command have to use one rule and one set of figures? [Consistency, Spec §FR-006]
- [x] CHK008 Are the rules for an offline role consistent between the scenario, the edge case and FR-003? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK009 Can each success criterion be measured with figures of the planted period? [Measurability, Spec §SC-001 to SC-004]
- [x] CHK010 Is each planted fault of the acceptance named with the expected result? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 Is a period without a comparable call covered, so that nothing reads as 0%? [Coverage, Spec §US2 scenario 5]
- [x] CHK012 Is a call without any estimate covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is it covered that saving another setting keeps the limit? [Coverage, Spec §FR-003]

## Non-Functional Requirements

- [x] CHK014 Are "nothing written, nothing sent" and the unchanged spend rules stated as requirements? [Safety, Spec §FR-007]
- [x] CHK015 Are keyboard and spoken name required for the new field? [Accessibility, Spec §FR-004]

## Dependencies & Assumptions

- [x] CHK016 Is it stated what MG-1375 has to deliver first? [Dependency, Spec §Dependencies]
