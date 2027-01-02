# Made-from version checklist: A sent song can say which version it was made from (MG-4772)

**Purpose**: Test how well the requirements are written: routes, refusals, what would be lost, and silence without the argument
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: the outside reader ticks a box when the requirement is written well enough. The builder leaves every box open.

## Requirement Completeness

- [ ] CHK001 Is every route that takes a whole song, album or plan from the caller either listed or named as left out with a reason? [Completeness, Spec FR-001, Research R6]
- [ ] CHK002 Is it specified for each kind of content what the refusal must name as lost? [Completeness, Spec FR-004]
- [ ] CHK003 Is it specified where the argument must be described for callers? [Completeness, Spec FR-008]

## Requirement Clarity

- [ ] CHK004 Is "another version" defined so that two readers would decide the same case alike? [Clarity, Spec FR-002]
- [ ] CHK005 Are the accepted forms of a version given for every route? [Clarity, Contract]
- [ ] CHK006 Is the range of versions that is searched stated as a number? [Clarity, Spec FR-005]

## Requirement Consistency

- [ ] CHK007 Do the refusal's wording and code agree with MG-4736 on every route, with the album's difference stated? [Consistency, Spec FR-003, Contract]
- [ ] CHK008 Is the order of the old-token refusal and the made-from refusal stated the same way in all documents? [Consistency, Edge Cases, Research R5]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are requirements defined for a named version with the same content as the current one? [Coverage, Spec FR-002]
- [ ] CHK010 Are requirements defined for a version that is unknown, unreadable or of another branch? [Coverage, Spec FR-005, Edge Cases]
- [ ] CHK011 Are requirements defined for the argument without complete content? [Coverage, Spec FR-009]
- [ ] CHK012 Is it specified that previews follow the same rule as storing? [Coverage, User Story 1]

## Acceptance Criteria Quality

- [ ] CHK013 Can "nothing stored" be measured on every route? [Measurability, Spec SC-001]
- [ ] CHK014 Can "exactly as before" be checked without the argument? [Measurability, Spec FR-006, SC-003]

## Dependencies & Assumptions

- [ ] CHK015 Is the limit stated that a caller who names the wrong version is believed? [Assumption]
- [ ] CHK016 Is the relation to MG-4736, MG-4737 and MG-4766 stated? [Dependency, Assumptions]
