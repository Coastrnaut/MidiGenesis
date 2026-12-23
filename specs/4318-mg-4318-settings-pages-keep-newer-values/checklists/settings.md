# Settings Requirements Checklist: A settings page changes only what the person changed there

**Purpose**: Validate that the requirements say exactly what each save changes and what it leaves alone
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that an independent reader found the requirement well written. It does not mean that code is done. The boxes
are open for that reader.

## Requirement Completeness

- [ ] CHK001 - Is every place in the studio that stores provider settings listed, with whether it holds an old copy? [Completeness, Research, Table]
- [ ] CHK002 - Is it stated for every control which settings its save changes? [Completeness, Contract, Spec §FR-002 to §FR-005]
- [ ] CHK003 - Is a place with an old copy that is not repaired named, with the reason? [Completeness, Research, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK004 - Is "changed by the person" defined for a page with several fields and one button? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is "the last press wins" limited to the one setting without a doubt? [Clarity, Spec §FR-006]
- [ ] CHK006 - Is it clear when a limit of the Models panel follows a provider parameter and when it does not? [Clarity, Spec §FR-004]
- [ ] CHK007 - Is it clear what happens to the output limit when a detected model is used? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK008 - Do "Reset sets all" and "a limit set elsewhere stays" fit together? [Consistency, Spec §FR-004, §US3]
- [ ] CHK009 - Do the edge cases about Connect AI and the local offer fit FR-001? [Consistency, Spec §Edge Cases]
- [ ] CHK010 - Do the contract and FR-002 to FR-005 name the same controls? [Consistency, Contract]

## Acceptance Criteria Quality

- [ ] CHK011 - Can "differs only in the settings of that step" be measured without looking at the code? [Measurability, Spec §SC-002]
- [ ] CHK012 - Is there a scenario or a criterion for each of the 4 pages? [Acceptance Criteria, Spec §US1 to §US4]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are a second page and a second program both covered as the "other place"? [Coverage, Spec §US2, §US4]
- [ ] CHK014 - Is it defined what happens to text the person typed and has not saved? [Edge Case, Spec §FR-007]
- [ ] CHK015 - Is a changed list of hosts or servers covered when an entry is removed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is a refused save covered? [Coverage, Exception, Spec §Edge Cases]
- [ ] CHK017 - Is the case covered that the provider was changed elsewhere while a model is typed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK018 - Is it required that a save sends no request and shows no key? [Security, Spec §FR-009]

## Dependencies & Assumptions

- [ ] CHK019 - Is the limit of the promise for two saves in the same instant stated? [Assumption, Spec §Assumptions]
- [ ] CHK020 - Which public page names this behaviour, and does it change with this feature? [Documentation, Plan §Public pages]

## Notes

- `/speckit-implement` reads the state of the boxes and does not change it.
