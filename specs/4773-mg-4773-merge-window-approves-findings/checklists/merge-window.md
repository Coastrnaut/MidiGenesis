# Merge window checklist: The merge window shows and approves each finding (MG-4773)

**Purpose**: Test how well the requirements are written: what is shown, what an approval covers, refusals, accessibility
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: the outside reader ticks a box when the requirement is written well enough. The builder leaves every box open.

## Requirement Completeness

- [ ] CHK001 Is it specified which song's findings are shown while conflicts are being answered? [Completeness, Spec FR-001]
- [ ] CHK002 Is the state of an approval specified at first, after a changed answer and after a new Prepare? [Completeness, Spec FR-002, FR-004, User Story 2]
- [ ] CHK003 Is it specified what the stored version records? [Completeness, Spec FR-005]

## Requirement Clarity

- [ ] CHK004 Is the source of the sentences named, so that no second wording can arise? [Clarity, Spec FR-001]
- [ ] CHK005 Is the answer to Merge with open approvals specified, including what stays? [Clarity, Spec FR-003, User Story 1]

## Requirement Consistency

- [ ] CHK006 Do the requirements agree with the command line's rule that an approval covers the merge that is stored? [Consistency, Spec SC-003]
- [ ] CHK007 Is the division between this feature and MG-745, MG-1621, MG-2618 and MG-2663 free of overlap? [Consistency, Research R1]

## Scenario and Edge Case Coverage

- [ ] CHK008 Are requirements defined for a song that changes while the window is open? [Coverage, Edge Cases]
- [ ] CHK009 Are requirements defined for answers that cannot be combined? [Coverage, Edge Cases]
- [ ] CHK010 Are requirements defined for a merge without findings? [Coverage, Spec FR-006]

## Non-Functional Requirements

- [ ] CHK011 Are keyboard and screen reader requirements stated so that they can be checked? [Measurability, Spec FR-007]

## Acceptance Criteria Quality

- [ ] CHK012 Can each success criterion be measured on the window itself? [Measurability, Spec SC-001 to SC-004]
