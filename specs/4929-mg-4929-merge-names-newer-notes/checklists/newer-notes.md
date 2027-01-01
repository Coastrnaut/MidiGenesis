# Newer notes checklist: A merge names the newer notes that it takes out (MG-4929)

**Purpose**: Test how well the requirements are written: what is named, the quiet cases, the window, the two stale writers
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: the outside reader ticks a box when the requirement is written well enough. The builder leaves every box open.

## Requirement Completeness

- [ ] CHK001 Are all routes that merge a draft listed? [Completeness, Spec FR-001, Research R1]
- [ ] CHK002 Is it specified what the answer says before and after storing? [Completeness, Spec FR-001, User Story 1]
- [ ] CHK003 Are both writers with a second reading of the head named, with the expected refusal? [Completeness, Spec FR-007]

## Requirement Clarity

- [ ] CHK004 Is "newer notes" defined by a rule that can be checked, or by a reference that defines it? [Clarity, Spec FR-001, Key Entities]
- [ ] CHK005 Is the difference between the words for a merge and for a promotion stated with its reason? [Clarity, Spec FR-002, Clarifications]

## Requirement Consistency

- [ ] CHK006 Is the change to MG-4737 FR-008 stated without a contradiction? [Consistency, Spec FR-006, Assumptions]
- [ ] CHK007 Is the division between this feature, MG-2618 and MG-4930 free of overlap? [Consistency, Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK008 Are requirements defined for open conflicts and changed answers? [Coverage, Spec FR-004, Edge Cases]
- [ ] CHK009 Are requirements defined for a merge of part of the song? [Coverage, User Story 2]
- [ ] CHK010 Is the quiet case specified strictly enough to test? [Coverage, Spec FR-005]

## Acceptance Criteria Quality

- [ ] CHK011 Can each success criterion be measured on every route? [Measurability, Spec SC-001 to SC-004]
